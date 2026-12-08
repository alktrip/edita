# Fase 120 — Importar desde Notepad++ (para la 1.1)

Fecha: 2026-12-07 · Rama: `feature/importar-npp` (no se mezcla en `main` antes de la 1.0)

## Por qué

Edita quiere ser la alternativa a Notepad++ en Linux. Hasta ahora, traer la configuración de Notepad++ eran varios pasos a mano: copiar `shortcuts.xml`, importar los temas uno a uno, importar cada lenguaje… (sección «¿Vienes de Notepad++?» del README). Notepad++ no tiene un asistente así, porque no lo necesita. Edita lo necesita, porque su usuario viene de otro sistema.

## Qué se hizo

- **`nppimport`** (`src/ui/NppImport.{h,cpp}`), sin interfaz y con pruebas:
  - `detect(home, mountRoots)` busca `%APPDATA%\Notepad++` (`AppData/Roaming` o `Application Data`) en:
    - los prefijos de Wine: `~/.wine`, `$WINEPREFIX`, `~/.local/share/wineprefixes/*`;
    - Bottles, nativo y Flatpak;
    - PlayOnLinux;
    - las particiones de Windows montadas en `/media/<usuario>`, `/run/media/<usuario>` y `/mnt`.

    También busca la carpeta del programa (`Program Files` o `Program Files (x86)`), que tiene `autoCompletion\`.
  - `scan(dir, programDir)` cuenta lo que se puede importar. Una carpeta elegida a mano también vale: una copia de `%APPDATA%\Notepad++` o un Notepad++ portable.
  - `run(source, items, configDir)` importa:
    - **`shortcuts.xml`** se mezcla con los lectores y escritores de Edita (`readMacros`, `readUserCommands`, `readShortcuts`…):
      - una macro de N++ reemplaza a la de Edita con el mismo nombre;
      - las órdenes de Ejecutar de Edita con el mismo nombre se quedan, porque las de serie ya están adaptadas a Linux;
      - las órdenes que solo funcionan en Windows (`.exe`, `.bat`, `C:\`, `\\servidor`, `%VAR%`, `cmd`, `powershell`) se dejan fuera;
      - los atajos de N++ ganan, y los de los plugins pasan de `x.dll` a `x.so`.
    - **`stylers.xml`** y **`contextMenu.xml`** se reemplazan si se pueden leer.
    - **Temas, lenguajes, analizadores y archivos de API** se añaden, menos los que Edita ya trae en una versión más nueva. Los lenguajes pasan por `UserLanguages::importFile`. De `overrideMap.xml` solo se añaden las asociaciones de los analizadores importados, sobre el mapa de Edita.
    - Antes de reemplazar un archivo de Edita, se copia en `npp-import/<fecha-hora>/`.
    - Importar dos veces da lo mismo.
- **`NppImportDialog`**:
  - muestra lo encontrado, con un botón «Elegir carpeta…» y la explicación de dónde copiar la carpeta si no se encontró nada;
  - una casilla por parte, con lo que trae (cuántas macros, los nombres de los temas…).
- **Configuración › Importar › Importar desde Notepad++…** (`actionImportFromNpp`):
  - muestra un informe con lo importado, lo que no y por qué, y dónde quedó la copia;
  - vuelve a leer los lenguajes, que se pueden usar sin reiniciar;
  - ofrece reiniciar si cambiaron atajos, estilos o menús.
- F1 en el diálogo abre la sección nueva «Importar desde Notepad++» del manual (capítulo 14, en inglés y español). Las traducciones están completas, con los plurales.

## Pruebas

- `tst_nppimport` (nueva), con una configuración de N++ de prueba en `tests/fixtures/nppimport`:
  - qué órdenes se consideran de Windows;
  - la detección en Wine, Bottles y una partición montada;
  - lo que cuenta `scan`;
  - la mezcla completa;
  - importar dos veces;
  - importar solo una parte;
  - una configuración de Edita vacía;
  - archivos dañados, que no tocan los de Edita.
- `tst_importmenu`, `importFromNotepadPlusPlus`: el menú, el diálogo y la importación desde la ventana. Encontró que los lenguajes importados no se veían hasta reiniciar.
- GCC: 83/83. Clang y GCC 12 + Qt 6.8.3 (la CI, lanzada a mano en la rama): ver el registro del commit.

## Pendiente al mezclar después de la 1.0

- Añadir la fase 120 a `historial.md` y `fase1-analisis.md`. No se tocan aquí para no chocar con lo que entre en `main` antes.
- Actualizar la sección «¿Vienes de Notepad++?» del README y de la página: un solo paso en lugar de la tabla.
