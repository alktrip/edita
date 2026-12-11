# Empaquetado: AppImage, .deb, .rpm, Flatpak, Snap y AUR

`packaging/appimage/build-appimage.sh` genera `dist/Edita-<versión>-<arquitectura>.AppImage` (x86_64 o aarch64, la del equipo donde se ejecuta): un solo archivo ejecutable con Edita, Qt, sus plugins (Python Script y el de ejemplo) y Python.

```sh
editor/packaging/appimage/build-appimage.sh     # deja dist/Edita-<versión>-x86_64.AppImage
chmod +x dist/Edita-*.AppImage && ./dist/Edita-*.AppImage
```

Necesita `cmake`, `ninja`, `curl`, `qmake6` y `python3`, además de lo que pide la compilación normal. La primera vez descarga [linuxdeploy](https://github.com/linuxdeploy/linuxdeploy) y su [plugin de Qt](https://github.com/linuxdeploy/linuxdeploy-plugin-qt) a `build-appimage/tools/`. Compila en `build-appimage/build` (Release, sin pruebas), así que no toca `build/`.

## Qué hace

1. Instala Edita en `build-appimage/AppDir` con prefijo `/usr`. Edita busca sus datos (`../share/edita`) y sus plugins (`../lib/edita/plugins`) junto al ejecutable, así que funciona igual dentro del AppImage.
2. Copia la biblioteca estándar de Python (sin pruebas, IDLE ni Tk) a `usr/lib/python3.X`. Python Script la usa cuando la encuentra junto a él; si no, usa la del sistema. Así funciona aunque el sistema tenga otra versión de Python o no tenga Python.
3. linuxdeploy copia Qt y las bibliotecas de las que dependen Edita, sus plugins y los módulos de Python. Qt va con sus plugins de X11, Wayland y `offscreen` (sin pantalla), y con sus traducciones (`qtbase_es.qm`). Las bibliotecas base del sistema (glibc, OpenGL, X11…) no se copian.
4. Pone un `AppRun` que arranca `usr/bin/edita` por su ruta real. Si se arrancara por el enlace que crea linuxdeploy, Qt no encontraría `qt.conf` ni sus plugins.

Detalles:

- Solo se incluyen los plugins de Qt propios de Qt. Los que instalan otros en la misma carpeta (los formatos de imagen `kimg_*` de KDE, el tema de Plasma, estilos) arrastrarían sus bibliotecas. El script le pasa a linuxdeploy un `qmake` que apunta a una copia filtrada.
- No se quitan los símbolos (`NO_STRIP=1`): el `strip` de linuxdeploy no entiende las bibliotecas de distribuciones recientes, que además ya vienen sin símbolos de depuración.

## En qué sistemas funciona

El AppImage usa la glibc del sistema donde se ejecuta: necesita una igual o más nueva que la del equipo donde se generó. Generado con `build-appimage.sh` en Arch (glibc 2.44), solo funciona en distribuciones igual de recientes.

Para que funcione en casi todas, está `build-portable.sh` ([fase 24](fase24.md)). Genera el AppImage dentro de Ubuntu 22.04 (glibc 2.35) con el Qt 6.8 oficial, sin Docker ni privilegios:

```sh
editor/packaging/appimage/build-portable.sh     # Ubuntu 22.04+, Debian 12+, Fedora 36+…
```

Descarga el sistema base de Ubuntu (comprobado con su SHA-256) a `build-portable/rootfs`. Entra en él con `unshare` y `chroot`, instala allí el compilador, las bibliotecas y Qt (con aqtinstall), y ejecuta `build-appimage.sh`. Necesita `unshare` con `--map-auto` (rangos en `/etc/subuid` y `/etc/subgid`), `curl` e internet la primera vez.

`build-appimage.sh` acepta `QMAKE_BIN` (el qmake del Qt que se empaqueta) y `CMAKE_EXTRA` (más opciones para cmake), para usarlo con otro Qt.

## Limitaciones

- **Plugins compilados desde su código (recetas, fase 15):** dentro del AppImage se compilan con el Qt del AppImage, cuyas cabeceras públicas (QtCore, QtGui, QtWidgets) van en `share/edita/plugin-sdk/qt/include`, y no con el del sistema. Así cargan aunque el Qt del sistema sea más nuevo ([fase 24](fase24.md)). Hacen falta cmake y un compilador de C++; las cabeceras de Qt del sistema no.
- La integración con el escritorio va por el portal de XDG (`xdgdesktopportal`), que también da el diálogo de archivos del escritorio. El tema de Plasma no va incluido.

## Para las distribuciones

Un paquete de una distribución se actualiza con su gestor de paquetes. Para que Edita no busque versiones nuevas en GitHub (ni muestre **Ayuda › Buscar actualizaciones**), se compila con `-DEDITA_UPDATE_CHECK=OFF` ([fase 64](fase64.md)). El AppImage la deja activada.

## El paquete .deb

Al terminar, `build-appimage.sh` llama a `packaging/deb/build-deb.sh` si hay `dpkg-deb` (Debian, Ubuntu; también dentro de `build-portable.sh`), que deja `dist/edita_<versión>_amd64.deb` ([fase 76](fase76.md)). La versión cambia el guion por `~` (`0.9.0~beta.9`), para que dpkg la ponga antes de la `0.9.0`.

Debian 12 y Ubuntu 22.04 y 24.04 traen un Qt más viejo que el 6.7 que necesita Edita, así que el paquete lleva el mismo AppDir que el AppImage, con su Qt:

| Ruta | Qué es |
|---|---|
| `/opt/edita/usr/…` | El AppDir: Edita, Qt, los plugins, Python y los datos |
| `/usr/bin/edita` | Enlace a `/opt/edita/usr/bin/edita`. Edita sigue el enlace y encuentra `qt.conf` y sus datos |
| `/usr/share/applications/edita.desktop`, `/usr/share/icons/hicolor/…` | El menú, los tipos de archivo de **Abrir con** y el ícono |
| `/usr/share/doc/edita/copyright` | La licencia y `NOTICE` |

Las dependencias (glibc, OpenGL, X11, fontconfig… lo que tampoco lleva el AppImage) las calcula `dpkg-shlibdeps`, del paquete dpkg-dev. Sin él se usa una lista fija. La CI lo publica junto al AppImage en cada release y en el release «continuous».


## El paquete .rpm

Si hay `rpmbuild` (paquete `rpm` en Debian y Ubuntu, `rpm-build` en Fedora), `build-appimage.sh` también llama a `packaging/rpm/build-rpm.sh`, que deja `dist/edita-<versión>-1.<arquitectura>.rpm` ([fase 86](fase86.md)). Es para Fedora, openSUSE y compatibles, con el mismo contenido que el .deb: el AppDir en `/opt/edita`, el enlace `/usr/bin/edita`, el menú y los iconos.

- La versión cambia el guion por `~` (`1.0.0~rc.1`), como en el .deb: rpm la ordena antes que la `1.0.0`.
- rpmbuild calcula las dependencias de los ELF con nombres de biblioteca (`libGL.so.1()(64bit)`), que valen en cualquier distribución. Se quitan las bibliotecas que ya van dentro (Qt, ICU, Python…) y los intérpretes de los scripts de la biblioteca de Python. El paquete no anuncia como suyas las bibliotecas de `/opt/edita`, para no ocupar el lugar de las del sistema.
- No se generan símbolos de depuración ni se pasa `strip` ni se compila el bytecode de Python: todo va tal cual en el AppDir.

## x86_64 y arm64

Los tres formatos se generan para la arquitectura del equipo (`uname -m`): `x86_64` y `aarch64` en el AppImage y el .rpm, y `amd64` y `arm64` en el .deb. La CI compila, prueba y empaqueta en las dos, con un runner de GitHub para cada una y el Qt 6.8.3 oficial de cada una. x86_64 se compila en Ubuntu 22.04 (glibc 2.35). arm64 se compila en Ubuntu 24.04 (glibc 2.39), porque el Qt oficial para arm64 está compilado con glibc 2.38: la versión ARM necesita Ubuntu 24.04, Debian 13, Raspberry Pi OS 13 o Fedora 40 y posteriores. Luego instala el .rpm en Fedora 41 y el .deb en Debian 12 (x86_64) o 13 (arm64), en contenedores limpios, y comprueba que Edita arranca. Solo si todo pasa se publican los seis archivos.

El catálogo de plugins publica binarios de x86_64. En arm64, el administrador de plugins ofrece compilar cada plugin desde su receta (hacen falta cmake y un compilador de C++), como cuando el binario no sirve para el equipo. Que las recetas compilen en arm64 todavía no se ha probado.

## AUR

`packaging/aur/PKGBUILD` compila Edita desde el tarball de la etiqueta con el Qt de Arch, sin `-Werror` y con `-DEDITA_UPDATE_CHECK=OFF`, y lo instala en `/usr`. Cómo publicar una versión: [packaging/aur/README.md](../packaging/aur/README.md).

## Flatpak

El manifiesto vive en este repositorio, en [`packaging/flatpak/io.github.alktrip.Edita.yml`](../packaging/flatpak/io.github.alktrip.Edita.yml). Compila Edita con el runtime de KDE de Flathub y añade libzip y host-spawn. `packaging/flatpak/build.sh` lo compila e instala para el usuario. La CI (`.github/workflows/flatpak.yml`) lo compila en cada cambio, pasa el linter de Flathub y guarda el `.flatpak` como artefacto.

Edita no se envía a Flathub por ahora (2026-12-03, fase 113): Flathub no acepta manifiestos ni solicitudes hechos o asistidos con IA y pide un historial de desarrollo más largo. Los detalles están en [`packaging/flatpak/README.md`](../packaging/flatpak/README.md). Cómo funciona Edita dentro de la sandbox está en la [fase 105](fase105.md), y las pruebas del paquete, en la [fase 106](fase106.md).

## Snap

`snap/snapcraft.yaml` arma el snap a partir del AppImage de la misma versión: los mismos binarios, con su Qt. Es classic, para poder ejecutar los programas del usuario. La Snap Store rechazó el confinamiento classic (2026-12-03), así que no se publica: `.github/workflows/snap.yml` lo construye, lo instala y comprueba que arranca, en x86_64 y arm64, cuando se lanza a mano. Las decisiones, el rechazo y cómo reactivarlo están en la [fase 109](fase109.md) y la [fase 113](fase113.md).

## AM y Portable Linux Apps

`packaging/am/` tiene los scripts de instalación de [AM](https://github.com/ivan-hc/AM) para x86_64 y arm64. AM instala y actualiza el AppImage de la última versión publicada, y su lista alimenta el catálogo [Portable Linux Apps](https://portable-linux-apps.github.io/en/apps.html). Cómo enviarlos está en `packaging/am/README.md`, y las pruebas, en la [fase 110](fase110.md).
