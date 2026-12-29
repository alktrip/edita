# Fase 128 — macOS, otra vez en marcha

Fecha: 2026-12-29

macOS estaba en pausa desde la fase 54 (3 de noviembre de 2026). Con un Mac para probar, se retoma: esta fase deja Edita compilando y con las pruebas en verde, y la CI lista para que siga así. Los atajos, el menú de la aplicación y los demás detalles de Mac van en la fase siguiente; la firma y la notarización, más adelante.

## Punto de partida

En un Mac Intel con macOS 26 (Apple Clang 21, SDK 26.5) y Qt 6.8.3, el código de la 1.0.1 compiló con `-Werror` sin cambios. No enlazaba, por AGL (ver abajo); resuelto eso, pasaron 78 de 81 suites.

## Qué se corrigió

| Problema | Arreglo |
|---|---|
| El SDK de macOS 26 ya no trae el framework AGL, que Qt 6.8 pide al enlazar (`framework 'AGL' not found`) | `WrapOpenGL_AGL` apunta a OpenGL, en `CMakeLists.txt` y en el SDK de plugins. Edita no usa AGL |
| Capa de compatibilidad con Win32: `DllMain`, `beNotified` y `messageProc` son opcionales y se declaraban débiles sin definir, que el enlazador de Apple rechaza | En macOS tienen una definición débil y oculta que no hace nada; la del plugin la sustituye al enlazar |
| SDK de plugins: `libQt6Widgets.so.6` y `--version-script` son de Linux | Los frameworks de Qt (`Contents/Frameworks` en el paquete) y `-exported_symbols_list` |
| Corrección de los `#include` de Windows: en un disco que no distingue mayúsculas, `"../Common/Util.H"` existe aunque el archivo sea `common/util.h`, y se quedaba como estaba | Cuenta el nombre real del archivo: el resultado es el mismo en cualquier sistema |
| `XDG_CACHE_HOME` no se respetaba en macOS (la prueba de EditaFTP escribía en la `~/Library/Caches` real) | `paths::cacheDir()`, con la misma regla que `XDG_CONFIG_HOME`, y lo mismo en EditaFTP |
| Pruebas que suponían Linux: `linux-` en la plataforma, `readelf`, `nm -D`, las cabeceras de Qt en `include/` | Sus equivalentes de macOS (`otool`, `nm -gU`, las cabeceras dentro de los frameworks) |

## Bibliotecas universales

`packaging/macos/build-deps.sh` compila OpenSSL (libcrypto), libzip y Hunspell, estáticas y para Apple Silicon e Intel, con versiones fijas y su SHA-256. Las de Homebrew son de una sola arquitectura. Con ellas, el paquete de macOS trae el corrector y la instalación de plugins `.zip`, que en la fase 38 faltaban.

## El `.dmg`

`build-dmg.sh` ya no pasa las pruebas (antes avisaba de los fallos y empaquetaba igual): van en su propio trabajo de la CI. Además:

- no incluye EditaFTP, que se distribuye con el catálogo;
- no lleva la ruta del código (`EDITA_SOURCE_DATA=OFF`);
- se detiene si falta libzip o Hunspell, si un archivo no tiene las dos arquitecturas o si pide una biblioteca de fuera del paquete.

## CI

`macos.yml` vuelve a correr al subir a `main` y en los pull requests: las pruebas en Apple Silicon (`macos-15`) y en Intel (`macos-15-intel`), y solo si pasan, el `.dmg` universal, que se abre para comprobar que arranca. Todavía no publica en los releases.

## Edita, para Mac y Linux

La interfaz (bienvenida, Acerca de), el manual, los README, la página, la guía de pruebas y los metadatos de los paquetes presentaban Edita como un editor para Linux. Ahora dicen «para Mac y Linux». Lo que todavía es solo de Linux se dice en su sitio: las descargas publicadas, los binarios del catálogo de plugins y Python Script. Las notas de versión y las páginas de fases anteriores no se tocan: cuentan lo que había entonces.

Dos sitios daban Linux por hecho:

- **Reportar un problema** escribía «Linux» como sistema también en un Mac: ahora, «Darwin», y sin mencionar el AppImage.
- **Importar plugins** solo aceptaba bibliotecas ELF: en macOS, Mach-O.

## Pendiente

- Python Script no se compila en macOS.
- El catálogo de plugins no tiene lista para macOS, y el `.dmg` no lleva las cabeceras de Qt para compilar recetas.
