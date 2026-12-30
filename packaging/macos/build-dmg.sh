#!/usr/bin/env bash
# Edita para macOS: compila, arma Edita.app (datos, plugins, icono y Qt) y crea el .dmg.
#
# Uso: packaging/macos/build-dmg.sh [carpeta de build]   (por defecto build-macos)
# Necesita Qt 6 (qmake/macdeployqt en el PATH o QT_ROOT_DIR), CMake, Ninja y pkg-config. Las
# pruebas van aparte (.github/workflows/macos.yml): sin ellas en verde no se empaqueta. Variables:
#   EDITA_ARCHS     arquitecturas (por defecto «arm64;x86_64»: universal, si Qt lo es)
#   EDITA_DEPS      OpenSSL, libzip y Hunspell (por defecto <build>-deps; build-deps.sh las
#                   compila si no están)
#   EDITA_SIGN      identidad de firma (por defecto «-»: firma ad hoc, sin notarizar)
#   EDITA_DIST      dónde dejar el .dmg (por defecto ../dist, junto al AppImage)
set -euo pipefail

SRC=$(cd "$(dirname "$0")/../.." && pwd)
BUILD=${1:-$SRC/build-macos}
ARCHS=${EDITA_ARCHS:-arm64;x86_64}
SIGN=${EDITA_SIGN:--}
DEPS=${EDITA_DEPS:-$BUILD-deps}
ARCH_NAME=$([ "$ARCHS" = "arm64;x86_64" ] && echo universal || echo "${ARCHS//;/-}")
DIST=${EDITA_DIST:-$SRC/../dist}
log() { printf '\n==> %s\n' "$*"; }

EDITA_ARCHS=$ARCHS "$SRC/packaging/macos/build-deps.sh" "$DEPS"
DEPS=$(cd "$DEPS" && pwd)

log "Compilando ($ARCHS) en $BUILD"
# Solo las de $DEPS: una de otro sitio (Homebrew, PKG_CONFIG_PATH) sería de una arquitectura
PKG_CONFIG_PATH="" PKG_CONFIG_LIBDIR="$DEPS/lib/pkgconfig" cmake -S "$SRC" -B "$BUILD" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_OSX_ARCHITECTURES="$ARCHS" \
    -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0 \
    -DOPENSSL_ROOT_DIR="$DEPS" \
    -DEDITA_BUILD_TESTS=OFF \
    -DEDITA_SOURCE_DATA=OFF \
    -DEDITA_PYTHONSCRIPT=OFF
cmake --build "$BUILD"
cache() { sed -n "s/^$1:[A-Z]*=//p" "$BUILD/CMakeCache.txt"; }
VERSION=$(cache EDITA_VERSION)
# Un paquete sin el corrector o sin instalar plugins .zip no se publica por descuido
for lib in LIBZIP HUNSPELL; do
    [ "$(cache ${lib}_FOUND)" = 1 ] || { echo "Falta $lib" >&2; exit 1; }
done

APP=$BUILD/Edita.app
log "Armando $APP"
CONTENTS=$APP/Contents
mkdir -p "$CONTENTS/Resources" "$CONTENTS/PlugIns/edita/plugins"
rm -rf "$CONTENTS/Resources/edita"
cp -R "$SRC/data" "$CONTENTS/Resources/edita"
mkdir -p "$CONTENTS/Resources/edita/plugin-sdk"
cp "$SRC/plugin-sdk/edita_plugin.h" "$SRC/third_party/scintilla/include/Scintilla.h" \
   "$SRC/third_party/scintilla/include/Sci_Position.h" "$CONTENTS/Resources/edita/plugin-sdk/"
cp -R "$SRC/plugin-sdk/compat" "$SRC/plugin-sdk/cmake" "$SRC/plugin-sdk/tools" "$CONTENTS/Resources/edita/plugin-sdk/"
# Las cabeceras de Qt (Core, Gui y Widgets, sin las privadas) para las recetas de plugins, como en el
# AppImage: se compilan con el Qt del paquete, sin otro Qt en el equipo
QMAKE=$(command -v qmake || echo "${QT_ROOT_DIR:-}/bin/qmake")
QT_LIBS=$("$QMAKE" -query QT_INSTALL_LIBS)
for module in QtCore QtGui QtWidgets; do
    dest=$CONTENTS/Resources/edita/plugin-sdk/qt/include/$module
    mkdir -p "$dest"
    tar -C "$QT_LIBS/$module.framework/Headers/" --exclude='./[0-9]*' -cf - . | tar -C "$dest" -xf -
done
EXTRA=()
for dir in "$BUILD"/plugins/*/; do
    name=$(basename "$dir")
    [ -f "$dir/$name.so" ] || continue
    # EditaFTP se distribuye con el catálogo de plugins (NO_INSTALL en plugins/CMakeLists.txt)
    [ "$name" = EditaFTP ] && continue
    # Solo el .so y sus datos (lib/, scripts/): nada del build (CMakeFiles, .lupdate…), que
    # además rompería la firma; las traducciones ya van dentro del .so
    dest=$CONTENTS/PlugIns/edita/plugins/$name
    rm -rf "$dest" && mkdir -p "$dest"
    cp "$dir/$name.so" "$dest/"
    for data in lib scripts; do
        [ -d "$dir/$data" ] && cp -R "$dir/$data" "$dest/"
    done
    EXTRA+=("-executable=$CONTENTS/PlugIns/edita/plugins/$name/$name.so")
done

# El icono: un .icns a partir del PNG de 512 (y los tamaños menores)
ICONSET=$BUILD/edita.iconset
rm -rf "$ICONSET" && mkdir -p "$ICONSET"
for size in 16 32 128 256 512; do
    sips -z $size $size "$SRC/resources/icons/hicolor/512x512/apps/edita.png" --out "$ICONSET/icon_${size}x${size}.png" >/dev/null
    double=$((size * 2))
    sips -z $double $double "$SRC/resources/icons/hicolor/512x512/apps/edita.png" --out "$ICONSET/icon_${size}x${size}@2x.png" >/dev/null
done
iconutil -c icns "$ICONSET" -o "$CONTENTS/Resources/edita.icns"

# macdeployqt solo pone «cocoa»; las recetas (--build-recipe y --check-plugin) corren sin pantalla
mkdir -p "$CONTENTS/PlugIns/platforms"
cp "$("$QMAKE" -query QT_INSTALL_PLUGINS)/platforms/libqoffscreen.dylib" "$CONTENTS/PlugIns/platforms/"
EXTRA+=("-executable=$CONTENTS/PlugIns/platforms/libqoffscreen.dylib")

log "Qt dentro del paquete (macdeployqt)"
MACDEPLOYQT=$(command -v macdeployqt || echo "${QT_ROOT_DIR:-}/bin/macdeployqt")
"$MACDEPLOYQT" "$APP" "${EXTRA[@]}" -verbose=1

log "Comprobaciones"
# Todo lo que se carga tiene las arquitecturas pedidas y solo pide bibliotecas del sistema o del
# paquete: una de Homebrew o del Qt del equipo no estaría en otra Mac
while IFS= read -r -d '' file; do
    file -b "$file" | grep -q Mach-O || continue
    # shellcheck disable=SC2086
    lipo "$file" -verify_arch ${ARCHS//;/ } || { echo "$file no tiene $ARCHS" >&2; exit 1; }
    outside=$(otool -L "$file" | sed -n 's/^[[:space:]]\(\/.*\) (compat.*/\1/p' | grep -vE '^/(System|usr/lib)/' || true)
    [ -z "$outside" ] || { printf '%s pide bibliotecas de fuera del paquete:\n%s\n' "$file" "$outside" >&2; exit 1; }
    # Las rutas de búsqueda del equipo que compila sobran
    otool -l "$file" | awk '/LC_RPATH/ {r=1} r && $1 == "path" {print $2; r=0}' | sort -u | { grep '^/' || true; } |
        while IFS= read -r rpath; do
            install_name_tool -delete_rpath "$rpath" "$file"
        done
done < <(find "$CONTENTS" -type f -print0)

log "Firma ($SIGN)"
# Con una identidad real, «hardened runtime» (para notarizar); ad hoc no: impediría
# cargar los plugins y Qt, que no llevan la misma firma
if [ "$SIGN" = "-" ]; then
    codesign --force --deep --sign - "$APP"
else
    codesign --force --deep --options runtime --timestamp --sign "$SIGN" "$APP"
fi
codesign --verify --deep --strict "$APP"

log "Imagen de disco"
mkdir -p "$DIST"
DMG=$DIST/Edita-$VERSION-macos-$ARCH_NAME.dmg
STAGE=$BUILD/dmg
rm -rf "$STAGE" "$DMG" && mkdir -p "$STAGE"
cp -R "$APP" "$STAGE/"
ln -s /Applications "$STAGE/Applications"
hdiutil create -volname "Edita $VERSION" -srcfolder "$STAGE" -ov -format UDZO "$DMG"
log "Listo: $DMG"
