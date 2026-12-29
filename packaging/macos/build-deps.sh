#!/usr/bin/env bash
# Las bibliotecas de Edita para macOS que no trae el sistema, universales (Apple Silicon e
# Intel) y estáticas: OpenSSL (libcrypto: la firma del catálogo de plugins), libzip (instalar
# plugins .zip) y Hunspell (el corrector). Las de Homebrew son de una sola arquitectura y piden
# una versión de macOS tan nueva como la del equipo.
#
# Uso: packaging/macos/build-deps.sh <carpeta de destino>
# Necesita las herramientas de Xcode, CMake y Ninja. Variables:
#   EDITA_ARCHS     arquitecturas (por defecto «arm64;x86_64»)
#   EDITA_MACOS     la versión mínima de macOS (por defecto 12.0)
# Si el destino ya las tiene con las mismas versiones y arquitecturas, no hace nada.
set -euo pipefail

OPENSSL_VERSION=3.5.10
LIBZIP_VERSION=1.12.1
LIBZIP_SHA256=3b66fe92cbc768d8d4d16e1427bfb7399e15d9c2795c2fc482e7b30a6332a422
HUNSPELL_VERSION=1.7.6
HUNSPELL_SHA256=9c650ace31d4d8cc1da925a9507c3de1d50f1a54857af2f72429f517d5d53467
OPENSSL_SHA256=809c73022dfbda5dc7c6c6908cb838d59cbbace61c02f4e6b5cbf0b3c456ca03

[ $# -eq 1 ] || { sed -n '2,12s/^# \{0,1\}//p' "$0" >&2; exit 2; }
mkdir -p "$1"
PREFIX=$(cd "$1" && pwd)
ARCHS=${EDITA_ARCHS:-arm64;x86_64}
export MACOSX_DEPLOYMENT_TARGET=${EDITA_MACOS:-12.0}
JOBS=$(sysctl -n hw.ncpu)
STAMP="openssl $OPENSSL_VERSION, libzip $LIBZIP_VERSION, hunspell $HUNSPELL_VERSION, $ARCHS, macOS $MACOSX_DEPLOYMENT_TARGET"
log() { printf '\n==> %s\n' "$*"; }
# quiet <orden…>: su salida solo se ve si falla
quiet() { "$@" >"$WORK/log" 2>&1 || { cat "$WORK/log" >&2; echo "Falló: $*" >&2; return 1; }; }

if [ "$(cat "$PREFIX/edita-deps.txt" 2>/dev/null)" = "$STAMP" ]; then
    log "Ya están en $PREFIX ($STAMP)"
    exit 0
fi

WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT
mkdir -p "$PREFIX/include" "$PREFIX/lib/pkgconfig"

# fetch <url> <sha256>: descarga, comprueba y extrae en $WORK
fetch() {
    local file=$WORK/${1##*/}
    log "${1##*/}"
    curl -fsSL --retry 5 -o "$file" "$1"
    echo "$2  $file" | shasum -a 256 -c - >/dev/null || { echo "SHA-256 distinto: $1" >&2; exit 1; }
    tar xzf "$file" -C "$WORK"
}
fetch "https://github.com/openssl/openssl/releases/download/openssl-$OPENSSL_VERSION/openssl-$OPENSSL_VERSION.tar.gz" "$OPENSSL_SHA256"
fetch "https://github.com/nih-at/libzip/releases/download/v$LIBZIP_VERSION/libzip-$LIBZIP_VERSION.tar.gz" "$LIBZIP_SHA256"
fetch "https://github.com/hunspell/hunspell/releases/download/v$HUNSPELL_VERSION/hunspell-$HUNSPELL_VERSION.tar.gz" "$HUNSPELL_SHA256"

# OpenSSL no compila dos arquitecturas a la vez: una por carpeta, y lipo las une
SLICES=()
for arch in ${ARCHS//;/ }; do
    log "OpenSSL $OPENSSL_VERSION ($arch)"
    mkdir "$WORK/openssl-$arch"
    (cd "$WORK/openssl-$arch"
     quiet "$WORK/openssl-$OPENSSL_VERSION/Configure" "darwin64-$arch-cc" no-shared no-tests no-docs no-apps no-module \
         --prefix="$PREFIX" --openssldir=/private/etc/ssl
     quiet make -j"$JOBS" build_generated
     quiet make -j"$JOBS" libcrypto.a)
    SLICES+=("$WORK/openssl-$arch/libcrypto.a")
done
lipo -create "${SLICES[@]}" -output "$PREFIX/lib/libcrypto.a"
rm -rf "$PREFIX/include/openssl"
cp -R "$WORK/openssl-$OPENSSL_VERSION/include/openssl" "$PREFIX/include/"
cp "$WORK/openssl-${ARCHS%%;*}"/include/openssl/*.h "$PREFIX/include/openssl/" # las generadas

COMMON=(-G Ninja -DCMAKE_BUILD_TYPE=Release "-DCMAKE_INSTALL_PREFIX=$PREFIX" -DCMAKE_INSTALL_LIBDIR=lib
        "-DCMAKE_OSX_ARCHITECTURES=$ARCHS" -DBUILD_SHARED_LIBS=OFF)
log "libzip $LIBZIP_VERSION"
quiet cmake -S "$WORK/libzip-$LIBZIP_VERSION" -B "$WORK/libzip" "${COMMON[@]}" \
    -DENABLE_BZIP2=OFF -DENABLE_LZMA=OFF -DENABLE_ZSTD=OFF -DENABLE_COMMONCRYPTO=OFF \
    -DENABLE_GNUTLS=OFF -DENABLE_MBEDTLS=OFF -DENABLE_OPENSSL=OFF \
    -DBUILD_TOOLS=OFF -DBUILD_REGRESS=OFF -DBUILD_OSSFUZZ=OFF -DBUILD_EXAMPLES=OFF -DBUILD_DOC=OFF
quiet cmake --build "$WORK/libzip" --target install

log "Hunspell $HUNSPELL_VERSION"
quiet cmake -S "$WORK/hunspell-$HUNSPELL_VERSION" -B "$WORK/hunspell" "${COMMON[@]}"
quiet cmake --build "$WORK/hunspell" --target install

# Los .pc: estáticas, así que con lo que cada una necesita (zlib es la del sistema)
cat >"$PREFIX/lib/pkgconfig/libzip.pc" <<EOF
Name: libzip
Description: library for handling zip archives
Version: $LIBZIP_VERSION
Libs: -L$PREFIX/lib -lzip -lz
Cflags: -I$PREFIX/include
EOF
cat >"$PREFIX/lib/pkgconfig/hunspell.pc" <<EOF
Name: hunspell
Description: Hunspell spellchecking library
Version: $HUNSPELL_VERSION
Libs: -L$PREFIX/lib -lhunspell-1.7
Cflags: -I$PREFIX/include/hunspell -DHUNSPELL_STATIC
EOF

for lib in libcrypto libzip libhunspell-1.7; do
    # shellcheck disable=SC2086
    lipo "$PREFIX/lib/$lib.a" -verify_arch ${ARCHS//;/ } || { echo "$lib.a no tiene $ARCHS" >&2; exit 1; }
done
echo "$STAMP" >"$PREFIX/edita-deps.txt"
log "Listas en $PREFIX ($STAMP)"
