# Fase 111 — Pruebas de aceptación

Fecha: 2026-11-30

## Por qué

El criterio de la 1.0 pide que al menos dos personas ajenas recorran la guía de pruebas (`PROBAR.md`), y hoy no hay ninguna. Las pruebas unitarias (más de 80 suites) prueban Edita compilado en el árbol de fuentes, sin pantalla. No ven lo que un usuario ve primero: el paquete instalado en su distribución, con sus bibliotecas y sus fuentes, en una ventana de verdad.

Estas pruebas recorren `PROBAR.md` de forma automática en el paquete instalado, en varias distribuciones, y guardan una captura de cada paso. No sustituyen a una persona que use Edita para su trabajo, porque no notan lo incómodo ni lo confuso. Sí encuentran lo que se rompe y lo que se ve mal.

## Cómo funcionan

- **`tests/acceptance/acceptance.py`** corre dentro de Edita con su propio Python Script: el plugin incluido, con la API del de Notepad++.
  - `run.sh` lo instala como `startup.py` de una configuración nueva, con Python Script al arrancar (`ATSTARTUP`).
  - Corre en un hilo propio: las llamadas a `notepad` y `editor` pasan al hilo de la interfaz y esta sigue pintándose.
  - Cada escenario comprueba resultados concretos, y uno que falla no para los demás. Al final escribe `results.json`.
- **`tests/acceptance/run.sh SALIDA ORDEN…`**:
  - prepara una configuración limpia (sin preguntas: un archivo cambiado fuera se recarga solo);
  - arranca Edita en una pantalla virtual (Xvfb) con un gestor de ventanas (Openbox);
  - hace una captura cuando el script la pide;
  - escribe `summary.md`, y sale con error si algún escenario falla.
- **Los 16 escenarios**, los de `PROBAR.md`:
  - **Archivos:** abrir en UTF-8, UTF-8 con BOM, Windows-1252, UTF-16 LE y con fines de línea CR; guardar conservando la codificación y el fin de línea (los bytes en disco); un archivo de 22 MB; un archivo cambiado fuera de Edita.
  - **Edición:** reemplazar con expresiones regulares; grabar y reproducir una macro.
  - **Notepad++:** sesiones (guardar, cerrar todo y volver a abrir); el mapa del documento y la lista de funciones.
  - **Herramientas:** Git (las marcas y el panel); la terminal; CSV (alinear) y JSON (formatear sin cambiar el orden de las claves); comparar con la versión guardada.
  - **Plugins incluidos:** MarkdownViewer++ y el detector de secretos.
  - **Aspecto y ayuda:** un tema oscuro y el manual.
- **CI** (`linux.yml`, trabajo `aceptacion`): en Ubuntu 22.04 y Arch con el AppImage, en Ubuntu 24.04, Debian 12 y Debian 13 (arm64) con el `.deb`, y en Fedora 41 y openSUSE Tumbleweed con el `.rpm`. Las capturas, el informe y el registro de Edita quedan como artefacto de cada ejecución, y el resumen, en la página de la ejecución. Por ahora no frena la publicación: si un escenario falla, se revisa antes de publicar.

## Lo que encontraron

La primera ejecución, con el AppImage de la rc.8, y la revisión de las capturas de la CI encontraron tres fallos reales y un error de documentación:

- **`NPPM_MENUCOMMAND` no encontraba las órdenes con identificador de Notepad++ que no se graban en macros:** el menú Macro, los paneles (mapa del documento 44080, lista de funciones 44084…), Acerca de o Preferencias. Un plugin o un script de Python que las pidiera no conseguía nada. `actionForCommand` las busca ahora también en esa tabla.
- **Detener la grabación de una macro con `IDM_MACRO_STOPRECORDINGMACRO` (42019)** no hacía nada: Edita no tenía ese identificador. En Notepad++ es el mismo conmutador que iniciar la grabación, y ahora en Edita también.
- **Los paréntesis por colores no cambiaban de paleta al cambiar de tema.** Con un tema oscuro como Monokai, los paréntesis y las llaves se quedaban con el azul del tema claro, casi invisibles, hasta la siguiente edición. Se vio en la captura del tema oscuro en openSUSE. Ahora se recalculan con el tema (`stylesChanged`); `tst_statusbar` lo comprueba con un cambio al tema del otro tipo y de vuelta.
- **El manual decía que Edita es para Linux y macOS**, con una sección para instalar un `.dmg` que no existe. Ahora dice que la versión para macOS está prevista después de la 1.0, en los dos idiomas. También se quitaron las otras referencias a macOS: solución de problemas, atajos, preferencias y plugins.

Con las correcciones pasan los 16 escenarios. El del archivo cambiado fuera necesita el gestor de ventanas: Edita comprueba los archivos al activarse su ventana, como Notepad++, y sin gestor ninguna ventana llega a estar activa.

## Pruebas

- `tst_plugins`: `NPPM_MENUCOMMAND` con 42018 (grabar), 42019 (detener) y 42021 (reproducir) graba y reproduce una macro.
- Las pruebas de aceptación:
  - con el AppImage de la rc.8, en Ubuntu 22.04 con Openbox: 15 de 16, y la que falla es la de la macro;
  - con Edita compilado con las correcciones: la macro y los paneles pasan.
