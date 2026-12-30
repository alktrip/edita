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
| En un Mac Intel con Homebrew se usaban sus cabeceras (`/usr/local/include`) en lugar de las de Edita: `/usr/bin/c++` las antepone con `CPATH` | `-idirafter /usr/local/include`, en `CMakeLists.txt` y en el SDK de plugins: quedan al final |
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

`macos.yml` vuelve a correr al subir a `main` y en los pull requests: las pruebas en Apple Silicon (`macos-15`) y en Intel (`macos-15-intel`), y solo si pasan, el `.dmg` universal, que se abre para comprobar que arranca. Al subir a `main`, el `.dmg` va al release `continuous`; en las versiones, todavía no.

## Edita, para Mac y Linux

La interfaz (bienvenida, Acerca de), el manual, los README, la página, la guía de pruebas y los metadatos de los paquetes presentaban Edita como un editor para Linux. Ahora dicen «para Mac y Linux». Lo que todavía es solo de Linux se dice en su sitio: las versiones estables y Python Script. Para Mac se publica el `.dmg` de desarrollo. Las notas de versión y las páginas de fases anteriores no se tocan: cuentan lo que había entonces.

Dos sitios daban Linux por hecho:

- **Reportar un problema** escribía «Linux» como sistema también en un Mac: ahora, «Darwin», y sin mencionar el AppImage.
- **Importar plugins** solo aceptaba bibliotecas ELF: en macOS, Mach-O.

## Plugins

Las 23 recetas del catálogo se compilaron en macOS y sus órdenes se ejecutaron dentro de Edita: que compile y cargue (`--check-plugin`) no basta para saber si hace lo suyo. Se ejecutaron en un Mac Intel; en Apple Silicon, la CI comprueba que compilan y cargan. Cinco no compilaban, y al ejecutarlas salieron fallos de la capa de compatibilidad que también afectaban a Linux.

| Problema | Arreglo |
|---|---|
| Un nombre del `.def` que el plugin no define (`isUnicode`, en los lexers) rompe el enlace con `-exported_symbols_list` (HLASM Lexer, OCaml Lexer) | Los nombres se exportan como patrón, que puede no coincidir con nada |
| `__declspec(selectany)` (ElasticTabstops) | `__attribute__((selectany))` si el compilador lo admite; si no, `weak` |
| `PeekNamedPipe` siempre decía que no había datos: Pork to Sausage no leía la salida del programa | Lee de verdad, sin consumir |
| «HTML Format» y «Rich Text Format» se copiaban con su nombre de Windows, que ningún programa de Linux o Mac busca (NppExport) | Se publican además como `text/html` y `text/rtf`; en macOS, `public.rtf` (`MacPasteboard`) |
| Rutas con `\` en `NPPM_DOOPEN` y otros mensajes con rutas: «Edit Configuration File» no encontraba el archivo | Se pasan a `/` |
| `NPPM_GETOPENFILENAMES` y sus variantes por vista no existían: ElasticTabstops cerraba la aplicación | Existen en la capa de compatibilidad |
| Abierta desde el Finder, la aplicación no ve `cmake` (el `PATH` no incluye Homebrew ni CMake.app) y no puede compilar recetas | Esas carpetas se agregan al final del `PATH` |

El `.dmg` lleva ahora las cabeceras de Qt, como el AppImage, y la plataforma `offscreen`, que usan `--build-recipe` y `--check-plugin`: sin ella, esas órdenes se cerraban al arrancar.

Los arreglos propios de cada plugin (XML Tools, JSON Viewer, MZC8051, NppExport) están en su receta, en `edita-plugins`. La CI de ese repositorio compila el catálogo también para Mac, con el `.dmg` que `macos.yml` sube al release `continuous`. Las listas publicadas cubren Linux (x86_64 y arm64) y macOS (Apple Silicon e Intel), con 21 plugins compilados por sistema. NppExport y SimplifyJson se publican solo como receta, por su licencia (GPL-2.0-only): el administrador los compila en el equipo.

## Lo que encontró la CI

| Problema | Arreglo |
|---|---|
| Edita se cerraba en Mac al mostrar un aviso de dos líneas o más: Clang 17 (Xcode 16.4) compilaba mal un bucle de `NotificationBar::present` | El bucle está escrito de otra forma; se comprobó en Intel y en Apple Silicon |
| El AppImage no abría en Arch Linux actualizado (`XML_GetCurrentLineNumber64`): el fontconfig de Arch la pide y la libexpat de Ubuntu 22.04 que llevaba el paquete no la tiene | El AppImage incluye libexpat 2.11.0, con su SHA-256 fijo |
| `tst_perf` rebasaba por poco su límite en el Mac Intel de la CI | Ese equipo, y solo ese, tiene el doble de margen (`EDITA_PERF_SLOW=2`) |

## Pendiente

- Usar Edita y los plugins a mano en un Mac con Apple Silicon: ahí solo se han pasado las pruebas de la CI.
- Atajos y menús propios de Mac.
- Firma y notarización de Apple.
- Python Script no se compila en macOS.
- MZC8051 busca `MZC8051.exe`, un compilador de Windows: fuera de Windows el plugin carga, pero no puede compilar.
