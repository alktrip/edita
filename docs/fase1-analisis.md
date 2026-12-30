# Fase 1 — Análisis de Notepad++ y plan del MVP

Referencia analizada: `referencia/npp` @ `6ea1128f` (19-oct-2026), Scintilla 5.6.6, Lexilla 5.5.3. Desde la [fase 78](fase78.md): `7fcd5b5` (Notepad++ 8.9.9), Scintilla 5.6.9, Lexilla 5.5.5.
Todas las rutas de código son relativas a `referencia/npp/PowerEditor/src/` salvo que se indique otra cosa.

---

## 0. Decisión que necesito antes de la Fase 0: QScintilla vs. Scintilla 5 (port Qt oficial)

Pediste Qt6 + QScintilla. Al revisar el código encontré un problema serio para el objetivo de que "el núcleo de edición se comporte igual":

| | **QScintilla 2.14.1** (`qscintilla-qt6` en Arch) | **Scintilla 5.6.6 `qt/ScintillaEditBase` + Lexilla 5.5.3** (lo que ya trae `referencia/npp`) |
|---|---|---|
| Versión de Scintilla | Rama 3.x (por verificar en Fase 0, creo que 3.10) | 5.6.6, la **misma** que usa N++ |
| Lexers | Integrados en la propia librería, sin `SCI_SETILEXER` ni Lexilla | Lexilla, `CreateLexer(nombre)`, igual que en `ScintillaEditView.cpp:2326-2333` |
| Parches de N++ | No se pueden aplicar sin recompilar QScintilla | Se compila el árbol ya parcheado de N++ |
| Regex Boost (`SCI_OWNREGEX`) | Habría que recompilar QScintilla | Se enlaza `boostregex/` igual que N++ |
| Lexers propios de N++ (`LexSearchResult`, `LexUser`, `LexObjC`) | No están | Están en `lexilla/lexers/` |
| `KEYWORDSET_MAX` | 8 | 30 (N++ lo parchea; `langs.xml` usa hasta 8 listas + 8 substyles) |
| Change history, APIs `*FULL` de 64 bits | No | Sí |
| Qt6 | Sí | Sí (`ScintillaEditBase.pro`: `equals(QT_MAJOR_VERSION, 6): QT += core5compat`, requiere `qt6-5compat`) |

Comparé el Scintilla/Lexilla de N++ con los zips originales de `PowerEditor/scintilla.original.forUpdating/`. Los parches son pocos (unas 28 líneas de diff en `scintilla/src`, más headers, `StyleContext`/`WordList` y 3 lexers añadidos), y el directorio `scintilla/qt/` está **sin modificar**. O sea, el port Qt oficial compila sobre el Scintilla parcheado de N++.

**Recomendación:** usar `ScintillaEditBase` + Lexilla + `boostregex` copiados de `referencia/npp` (todo con licencia compatible con GPLv3) y compilarlos con CMake como librerías estáticas dentro del proyecto. Sigue siendo Qt6 + Scintilla nativo en Linux, pero con el mismo motor, los mismos lexers y la misma regex que Notepad++. QScintilla obligaría a reimplementar o renunciar a parte del comportamiento, y los `styleID` de `stylers.xml` están pensados para Lexilla 5.

El resto del documento asume esta opción. Si prefieres QScintilla, cambian las Fases 0, 3 y 4. Lo indico en cada una.

---

## 1. Arquitectura de Notepad++

### 1.1 Visión general

```
winmain.cpp ─► Notepad_plus_Window (HWND marco, bucle de mensajes)
                   └─► Notepad_plus  (núcleo: vistas, pestañas, diálogos)
                         ├─ NppCommands.cpp      command(IDM_*) – menús/atajos (IDs en menuCmdID.h)
                         ├─ NppBigSwitch.cpp     WndProc: WM_* y mensajes de plugin NPPM_*
                         ├─ NppNotification.cpp  WM_NOTIFY de Scintilla y de las pestañas
                         ├─ NppIO.cpp            abrir/guardar/cerrar/sesiones
                         └─ Notepad_plus.cpp     lógica de vistas, buscar en archivos, etc.
NppParameters (singleton, Parameters.cpp/.h) ─► carga/guarda todos los XML
FileManager (singleton MainFileManager, Buffer.cpp) ─► dueño de todos los documentos
```

Todo se comunica por mensajes de Windows. La API de plugins es la misma (`NPPM_*`, `MISC/PluginsManager/Notepad_plus_msgs.h`).

### 1.2 Buffers y documentos — `ScintillaComponent/Buffer.h/.cpp`

- **Modelo:** `FileManager` es dueño de objetos `Buffer`, y `BufferID` es simplemente `Buffer*` (`Buffer.h:27`). Cada `Buffer` envuelve un `Document` de Scintilla (`SCI_CREATEDOCUMENT`, `Buffer.cpp:1000`) y guarda los metadatos: ruta, `LangType`, `_encoding`/`_unicodeMode`, `EolType`, dirty, solo lectura, timestamps, y **posición y plegado por vista** (`setPosition`/`getPosition`, `Buffer.cpp:680-716`, indexados por `ScintillaEditView*`).
- **Recuento de referencias:** `addBufferReference`/`closeBuffer` (`Buffer.cpp:919-943`). El documento se libera cuando ninguna vista lo usa.
- **Notificaciones:** `Buffer::doNotify(mask)` con flags `BufferChange*` (`Buffer.h:42-53`) → `FileManager::beNotifiedOfBufferChange` → `Notepad_plus::notifyBufferChanged` (`Notepad_plus.cpp:6729`), que actualiza pestañas, barra de estado y menús.
- **Carga:** `FileManager::loadFile` (`Buffer.cpp:944`) → `loadFileData` (`:1915`) → `copyFileContentToScintilla` (`:2103`). Usa una vista Scintilla oculta (`_pscratchTilla`): le asigna el documento nuevo con `SCI_SETDOCPOINTER` y añade el texto por bloques con `SCI_APPENDTEXT`. **Dentro de Scintilla el texto siempre está en UTF-8** y la conversión se hace al cargar y al guardar.
- **Detección de encoding** (`Buffer.cpp:2125-2215`), en este orden:
  1. BOM → `Utf8_16_Read::determineEncodingFromBOM` (`Utf8_16.h:116`).
  2. Sin BOM y con la opción `_detectEncoding` activa → `uchardet` (`FileManager::detectCodepage`, `Buffer.cpp:1808`; desactiva TIS-620 a propósito). El nombre del charset pasa a codepage con `EncodingMapper` (`EncodingMapper.cpp`).
  3. Si no hay resultado → heurística UTF-8 válido / ASCII de 7 bits (`Utf8_16_Read`, enum `u78`), o el codepage por defecto.
  - Semántica: `_encoding == -1` ⇒ familia Unicode (`_unicodeMode`: `uni8Bit`, `uniUTF8` con BOM, `uni16BE/LE`, `uniUTF8_NoBOM`, ver `MISC/Common/NppConstants.h:180`). Si no, `_encoding` es un codepage.
- **Fin de línea:** `getEOLFormatForm` (`Buffer.cpp:69`). Decide **el primer** fin de línea que aparece (CRLF→windows, CR→macos, LF→unix). Al activar el buffer se aplica con `SCI_SETEOLMODE` (`setCRLF`).
- **Guardado:** `FileManager::saveBuffer` (`Buffer.cpp:1453`). Toma `SCI_GETCHARACTERPOINTER`, convierte con `Utf8_16_Write` (familia Unicode, escribe el BOM si toca) o con `WcharMbcsConvertor::encode` (codepages), y escribe con `Win32_IO_File` (`MISC/Common/FileInterface.h:25`).
- **Detección de lenguaje:** por extensión con `NppParameters::getLangFromExt` (`Parameters.cpp:4457`; primero las extensiones de usuario de `stylers.xml` y después `langs.xml`), y por contenido con `detectLanguageFromTextBeginning` (shebang, `<?xml`, …; `Buffer.cpp:1821`).
- **Cambios externos:** `Buffer::checkFileState` (`Buffer.cpp:430`) y `Notepad_plus::checkModifiedDocument` (`Notepad_plus.cpp:4719`). *Queda fuera del MVP.*

### 1.3 Pestañas — `ScintillaComponent/DocTabView.*`, `WinControls/TabBar/TabBar.cpp`

- `DocTabView : TabBarPlus` (`DocTabView.h:32`). Cada pestaña guarda su `BufferID`, y la clase tiene `addBuffer`/`closeBuffer`/`activateBuffer`/`bufferUpdated`/`getIndexByBuffer`/`setBuffer` (`DocTabView.h:49-61`).
- **Clave del diseño: N documentos para solo 2 widgets editores.** `ScintillaEditView::activateBuffer` (`ScintillaEditView.cpp:2337`) guarda la posición y el plegado del buffer saliente, cambia el documento con `SCI_SETDOCPOINTER`, llama a `defineDocType` (estilos) y restaura la posición del entrante. El undo es por documento, así que sobrevive al cambiar de pestaña.
- `Notepad_plus::loadBufferIntoView` (`Notepad_plus.cpp:4842`) sustituye el "new 1" vacío si es la única pestaña. `Notepad_plus::activateBuffer` (`:5183`).
- Ciclo de vida: `doOpen` (`NppIO.cpp:213`), `doSave` (`:681`), `doClose` (`:852`), `fileSave/SaveAs/SaveAll/Close/CloseAll` (`NppIO.cpp:1139-2097`).

### 1.4 Vista dividida — `WinControls/SplitterContainer/*`, `Notepad_plus.cpp`

- Dos parejas fijas: `_mainDocTab`/`_mainEditView` y `_subDocTab`/`_subEditView` (`Notepad_plus.h:300-306`). Punteros a la pareja activa: `_pEditView`/`_pDocTab`, y `_activeView ∈ {MAIN_VIEW, SUB_VIEW}` (`:439`).
- `SplitterContainer` las contiene y permite girar la orientación. Funciones: `showView`/`hideView` (`Notepad_plus.cpp:4732/4776`), `switchEditViewTo` (`:4958`), y `docGotoAnotherEditView(TransferMove|TransferClone)` (`:5099`).
- **Clonar** = el mismo `Document` en las dos vistas (multivista nativa de Scintilla). Cada vista tiene su propio cursor gracias a la posición por vista del `Buffer`.
- Existe además `_invisibleEditView`, una vista oculta para operaciones en segundo plano (buscar en archivos, recoger marcadores para la sesión).

### 1.5 Lexers y estilos — `ScintillaComponent/ScintillaEditView.cpp`

- Tabla `LangType` → nombres: `ScintillaEditView::_langNameInfoArray` (`:99`). `_langName` enlaza con `langs.xml`/`stylers.xml`, y `_lexerID` es el nombre del lexer en Lexilla.
- `defineDocType(LangType)` (`:1750`):
  1. Aplica `<GlobalStyles>` de `stylers.xml` (Default Style → `STYLE_DEFAULT`, `SCI_STYLECLEARALL`, indicadores de búsqueda, etc.).
  2. Un `switch` de unos 96 casos llama a `setXxxLexer()`. La mayoría son una línea `setLexer(L_X, LIST_0|LIST_1…, baseStyleID, numSubStyles)` definida inline en `ScintillaEditView.h:741-1000`.
- `setLexer` (`:1524`):
  - `setLexerFromLangID` hace `SCI_SETILEXER(CreateLexer(lexerID))` (`:2326`).
  - `makeStyle` (`:1587`) aplica cada `<WordsStyle>` del `<LexerType>` (pasando por `setStyle`, `:896`, que gestiona el *Global override*).
  - `setKeywords` (`:1502`) une las keywords de `langs.xml` con las keywords de usuario del `keywordClass` en `stylers.xml`.
  - Substyles (`SCI_ALLOCATESUBSTYLES`) y propiedades de plegado.
- Algunos lenguajes tienen lógica propia: `setCppLexer` (`:1242`), `setHTMLLexer`, `setXmlLexer`, JS/PHP/ASP embebido, `setJsonLexer`, `setTypeScriptLexer`.
- Los lenguajes definidos por el usuario (UDL: `UserDefineDialog.cpp` + `LexUser`) *quedan fuera del MVP*.

### 1.6 Buscar / reemplazar — `ScintillaComponent/FindReplaceDlg.*`, `boostregex/`, `Notepad_plus.cpp`

- Opciones: `FindOption` (`FindReplaceDlg.h:85`). Modo `SearchType {FindNormal, FindExtended, FindRegex}` (`:82`). Ámbito `InWhat {ALL_OPEN_DOCS, FILES_IN_DIR, CURRENT_DOC, CURR_DOC_SELECTION, …}` (`:64`).
- Buscar siguiente: `processFindNext` (`FindReplaceDlg.cpp:2943`). Fija `SCI_SETSEARCHFLAGS` y usa `SCI_SEARCHINTARGET`, con las flags propias `SCFIND_REGEXP_EMPTYMATCH_*`, `SKIPCRLFASONE` (`:3038-3057`).
- Reemplazar: `processReplace` (`:3156`). Reemplazar todo, contar, marcar y buscar todo: `processAll`/`processRange` (`:3312/:3435`).
- Modo extendido (`\n \t \0 \xNN …`): clase `Searching` (`FindReplaceDlg.h:120`).
- **Regex:** es **Boost.Regex (standalone, incluido en `boostregex/boost`) conectado dentro de Scintilla**. Se compila Scintilla con `-DSCI_OWNREGEX -DBOOST_REGEX_STANDALONE` y `boostregex/BoostRegExSearch.cxx:266` implementa `CreateRegexSearch`, que `scintilla/src/Document.cxx:2338` llama en lugar del motor propio (ver `boostregex/nppSpecifics_mingw.mak`). Iteración sobre UTF-8: `UTF8DocumentIterator.cxx`. Así la sintaxis (lookbehind, `\R`, `(?s)`, recursión `(?R)`) es la de Boost/Perl.
- **Buscar en archivos:**
  - `Notepad_plus::findInFiles` (`Notepad_plus.cpp:2204`) → `createFilelistForFiles` → `getMatchedFileNames` (`:1871`, recorrido de directorio con filtros, recursivo y ocultos opcionales) → `findInFilelist`.
  - Por cada archivo, `FileManager::loadFileContentForSearch` (`Buffer.cpp:2250`) lo carga en un documento temporal en `_invisibleEditView` y se ejecuta `processAll(ProcessFindAll)`.
  - Los resultados van al panel `Finder` (`FindReplaceDlg.h:138`), que es otra vista Scintilla con el lexer `searchResult` (`lexilla/lexers/LexSearchResult.cxx`): `addFileNameTitle`/`addSearchLine`/`addFileHitCount` (`FindReplaceDlg.cpp:5702-5750`) y `finishFilesSearch` (`:6067`).
  - Reemplazar en archivos: `replaceInFiles` (`Notepad_plus.cpp:1987`).
  - Todo es **síncrono en el hilo de UI**, con un diálogo `Progress`.

### 1.7 Sesiones — `Parameters.h/.cpp`, `NppIO.cpp`

- Estructuras: `Session` (`Parameters.h:159`: `_activeView`, `_activeMainIndex`, `_activeSubIndex`, `_mainViewFiles`, `_subViewFiles`) y `sessionFileInfo` (`:123`: ruta, lenguaje, encoding, `Position` con `firstVisibleLine/startPos/endPos/selMode/xOffset…`, marcadores, plegados, readonly, fijada, ruta de backup).
- Guardar al salir: `saveCurrentSession` (`NppIO.cpp:3003`) → `getCurrentOpenedFiles` (`Notepad_plus.cpp:6509`) → `NppParameters::writeSession` (`Parameters.cpp:4830`) → `session.xml` (antes hace una copia `.inCaseOfCorruption.bak`).
  ```xml
  <NotepadPlus><Session activeView="0">
    <mainView activeIndex="1"><File firstVisibleLine=".." startPos=".." endPos=".." selMode=".." lang="C++" encoding="-1" filename="/ruta"/>…</mainView>
    <subView activeIndex="0">…</subView>
  </Session></NotepadPlus>
  ```
- Cargar: `NppParameters::loadSession` (`Parameters.cpp:3199`) / `getSessionFromXmlTree` (`:3416`) → `Notepad_plus::loadLastSession`/`loadSession` (`NppIO.cpp:2483/2494`).
- Los snapshots o backups periódicos de documentos sin guardar (`FileManager::backupCurrentBuffer`, `Buffer.cpp:1287`) *quedan fuera del MVP*.

### 1.8 Configuración — `Parameters.cpp`, `NppXml.h`

- `NppParameters::load` (`Parameters.cpp:1298`) resuelve `_userPath` (`%APPDATA%\Notepad++`, o la carpeta del exe si existe `doLocalConf.xml`). En el primer arranque **copia los `*.model.xml` al directorio del usuario** (`langs.model.xml` → `langs.xml`, `:1427-1467`; lo mismo con `stylers`, `shortcuts` y `contextMenu`).
- Archivos:
  - `langs.xml`: `<Language name ext commentLine…><Keywords name="instre1|instre2|type1..7|substyle1..8">`, 96 lenguajes.
  - `stylers.xml` y `installer/themes/*.xml` (mismo esquema): `<LexerStyles><LexerType name desc ext><WordsStyle name styleID fgColor bgColor fontName fontStyle fontSize keywordClass/>` y `<GlobalStyles><WidgetStyle…>`. Los colores van en **hex RGB**; N++ los convierte a `COLORREF` BGR.
  - `config.xml`: preferencias de GUI, historial de búsqueda, archivos recientes.
  - `session.xml`, `shortcuts.xml`, `contextMenu.xml`.
- Parseo: `feedKeyWordsParameters` (`:5980`), `feedStylerArray` (`:5276`), `feedGUIParameters` (`:6034`), `feedFindHistoryParameters` (`:3927`). Escritura: `createXmlTreeFromGUIParams` (`:7622`), `writeFindHistory` (`:8304`), `writeStyles` (`:8845`).
- XML: pugixml (incluido en `src/pugixml`) envuelto en `NppXml.h`.

---

## 2. Qué es portable y qué depende de Win32

### 2.1 Reutilizable tal cual (datos)

| Recurso | Ruta en la referencia |
|---|---|
| Definición de lenguajes y keywords | `PowerEditor/src/langs.model.xml` |
| Estilos por defecto | `PowerEditor/src/stylers.model.xml` |
| Temas (mismo esquema que stylers) | `PowerEditor/installer/themes/*.xml` |
| (post-MVP) localización, function list, APIs de autocompletado | `installer/nativeLang/`, `installer/functionList/`, `installer/APIs/` |

### 2.2 Código portable, reutilizable con poca adaptación

| Componente | Ruta | Nota |
|---|---|---|
| Scintilla 5.6.6 (parcheado) + port Qt | `scintilla/src`, `scintilla/include`, `scintilla/qt/ScintillaEditBase` | sin cambios |
| Lexilla 5.5.3 (parcheado) | `lexilla/` | incluye `LexSearchResult`, `LexUser` |
| Regex Boost | `boostregex/*` | solo depende de los internos de Scintilla |
| uchardet | `src/uchardet` | también existe como paquete en Arch (`uchardet 0.0.8`) |
| pugixml | `src/pugixml` | también como paquete (`pugixml 1.16`) |
| BOM / UTF-16 ↔ UTF-8 | `Utf8_16.cpp/.h` | 1 tipo Win32 |
| Nombres de charset | `EncodingMapper.cpp` | portable, pero mapea a **codepages de Windows**; hay que traducir a nombres de iconv |
| Lógica pura | `getEOLFormatForm`, `detectLanguageFromTextBeginning`, `getLangFromExt`, `_langNameInfoArray`, máscaras de `setXxxLexer`, `Searching::convertExtendedToString`, flags de `processFindNext` | se porta como tablas y funciones |
| Esquema `session.xml` | `Parameters.cpp:3416/4830` | se reimplementa compatible |

### 2.3 Hay que reescribir (atado a Win32)

- **Toda la UI:** `WinControls/*` (TabBar, SplitterContainer, DockingWnd, StaticDialog, StatusBar, ToolBar, Preference…), los `.rc`, `Notepad_plus_Window`, `NppBigSwitch` (WndProc), la UI de `FindReplaceDlg`, `DarkMode/`, `dpiManagerV2`.
- **E/S y sistema:** `Win32_IO_File`, `_wfopen`, `FILETIME`, `GetFullPathName`/`GetLongPathName`, `PathIsNetworkPath`, `CreateThread`, `ReadDirectoryChanges` (→ `QFileSystemWatcher`), registro.
- **Conversión de codepages:** `WcharMbcsConvertor` (`MISC/Common/Common.cpp`, usa `MultiByteToWideChar`) → **iconv** (glibc).
- **Cadenas:** `wchar_t`/`std::wstring` en todo el código → UTF-8 `std::string` en el núcleo y `QString` en la UI.
- Plugins (DLL + `NPPM_*`), impresión, `MiniDumper`, verificación de firmas: *fuera del MVP*.

Medida aproximada: `Buffer.cpp` tiene unos 63 puntos Win32 en 2 426 líneas (lógica muy aprovechable); `FindReplaceDlg.cpp`, unos 458 en 7 181 (casi todo UI); `EncodingMapper.cpp`, 0.

---

## 3. Alcance del MVP (y nada más)

| Funcionalidad | Referencia en N++ |
|---|---|
| Pestañas con varios archivos; nuevo, abrir, guardar, guardar como, guardar todo, cerrar | `DocTabView.*`, `NppIO.cpp:213/681/852/1139-2097`, `Notepad_plus.cpp:4842/5183` |
| Detección de encoding (BOM → uchardet → UTF-8/defecto) y conservación al guardar | `Buffer.cpp:1808, 2103-2232, 1453`, `Utf8_16.*`, `EncodingMapper.*` |
| Detección de EOL y conservación; conversión de EOL y de encoding desde menú | `Buffer.cpp:69`, `ScintillaEditView::setCRLF` |
| Resaltado con `langs.xml` + `stylers.xml` (+ temas con el mismo esquema) | `ScintillaEditView.cpp:99, 896, 1502-1640, 1750, 2326`, `Parameters.cpp:4457, 5276, 5980` |
| Buscar/reemplazar normal, extendido y regex (Boost) en el documento | `FindReplaceDlg.cpp:2943, 3156, 3312, 3435`, `boostregex/` |
| Buscar (y reemplazar) en archivos, con panel de resultados navegable | `Notepad_plus.cpp:1871, 1987, 2204`, `Buffer.cpp:2250`, `Finder` en `FindReplaceDlg.cpp:5702-6067` |
| Vista dividida: mover/clonar a la otra vista, girar orientación | `Notepad_plus.cpp:4732, 4776, 4958, 5099`, `SplitterContainer.*` |
| Restauración de sesión al reabrir (archivos, vista, pestaña activa, cursor, lenguaje, encoding) | `Parameters.h:123-172`, `Parameters.cpp:3416, 4830`, `NppIO.cpp:2483-2520, 3003`, `Notepad_plus.cpp:6509` |

**Explícitamente fuera:** plugins, macros, UDL, autocompletado, function list, paneles acoplables (salvo los resultados de búsqueda), impresión, diálogo de preferencias, modo oscuro propio, localización, backups/snapshots de no guardados, vigilancia de cambios externos, edición en columna avanzada, marcadores en sesión, actualizaciones.

---

## 4. Diseño propuesto para `./editor`

```
editor/
├─ CMakeLists.txt            (C++20, Ninja, -Wall -Wextra -Werror en código propio)
├─ COPYING                   (GPLv3) + AUTHORS / NOTICE con atribución a Notepad++, Scintilla, Lexilla, Boost, uchardet
├─ third_party/              (copiado de referencia/npp con su licencia; nunca se edita a mano)
│   ├─ scintilla/  (src, include, qt/ScintillaEditBase)
│   ├─ lexilla/
│   └─ boostregex/
├─ data/                     langs.model.xml, stylers.model.xml, themes/  → se instala en /usr/share/<app>/
├─ src/
│   ├─ core/      (sin Qt Widgets; testeable)  Document, DocumentManager, Encoding, Eol, LangRegistry, StyleSheet, Session, Search
│   ├─ config/    Paths (XDG: ~/.config/<app>/), ConfigStore
│   └─ ui/        MainWindow, EditorView (ScintillaEditBase), TabBar, SplitView, FindDialog, SearchResultsPanel
└─ tests/         QtTest con QT_QPA_PLATFORM=offscreen, fixtures/
```

Principio: `core/` replica el modelo de N++. Un `DocumentManager` es dueño de los documentos de Scintilla, y cada vista hace swap con `SCI_SETDOCPOINTER`. Los documentos se crean con una vista auxiliar invisible ("scratch"), como en N++. La UI solo traduce eventos de Qt.

Dependencias en Arch: `qt6-base qt6-5compat cmake ninja gcc`. Boost.Regex, pugixml y uchardet (la copia de N++, para detectar igual) van incluidos; iconv es de glibc; los tests usan QtTest.

---

## 5. Plan por fases con criterios de aceptación

Cada fase termina con: build limpio, `ctest` en verde y una demo manual corta. Comando de referencia para todas:

```sh
cmake -S editor -B build -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build
QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure
```

### Fase 0 — Esqueleto y toolchain
**Contenido:** CMake; librerías estáticas `scintilla_qt` (ScintillaEditBase con `-DSCI_OWNREGEX -DBOOST_REGEX_STANDALONE` + boostregex) y `lexilla`; ventana `QMainWindow` con un editor; COPYING/NOTICE; QtTest conectado a CTest. **✅ Completada, ver [fase0.md](fase0.md).**
**Aceptación:**
- [ ] El build compila desde cero en Arch sin warnings en `src/` (los de `third_party/` se silencian).
- [ ] `./build/editor` abre una ventana con un editor funcional (escribir, deshacer, copiar/pegar, IME en Wayland y X11).
- [ ] Test: `CreateLexer("cpp")`, `CreateLexer("searchResult")` y `CreateLexer("user")` devuelven no nulo.
- [ ] Test: buscar con regex `(?<=a)b` en `"ab"` encuentra la posición 1. El lookbehind no lo soporta el motor nativo de Scintilla, así que esto **demuestra que Boost está enganchado**.
- [ ] Test: `SCI_GETCODEPAGE == SC_CP_UTF8` por defecto.

### Fase 1 — Núcleo de documentos (sin UI)
**Contenido:** `Paths` (XDG), `Document`/`DocumentManager` (port de `FileManager`/`Buffer`: carga por bloques, metadatos, notificaciones por máscara), `Encoding` (BOM + uchardet + validación UTF-8 + iconv, tabla de nombres a partir de `EncodingMapper`), `Eol`. **✅ Completada, ver [fase1.md](fase1.md).**
**Aceptación:**
- [ ] Fixtures en `tests/fixtures/encoding/`: UTF-8, UTF-8 con BOM, UTF-16 LE/BE con BOM, Windows-1252, ISO-8859-15, Shift_JIS, GB18030, ASCII puro y archivo vacío. Para cada uno, la detección coincide con una tabla esperada y **cargar + guardar sin editar da un archivo idéntico byte a byte** (`cmp`).
- [ ] Fixtures con CRLF, LF, CR y mixto: el EOL detectado sigue la regla del "primero que aparece" de `getEOLFormatForm`, y el guardado lo conserva.
- [ ] Convertir EOL y convertir encoding (p. ej. 1252 → UTF-8) da la salida esperada.
- [ ] Un archivo de 100 MB carga en < 2 s en release (medido en el test, marcado `[.perf]`).
- [ ] Una ruta inexistente o sin permisos devuelve error, no excepción ni crash.

### Fase 2 — Pestañas, abrir/guardar en la UI
**Contenido:** `MainWindow`, `EditorView` con swap de documentos, `TabBar` con `BufferID` por pestaña, menú Archivo, menús Codificación y Fin de línea, barra de estado (lenguaje, encoding, EOL, línea:columna), arrastrar y soltar, archivos por línea de comandos. **✅ Completada, ver [fase2.md](fase2.md).**
**Aceptación (QtTest offscreen salvo lo indicado):**
- [ ] Abrir 3 archivos crea 3 pestañas; abrir uno que ya está abierto activa su pestaña sin duplicarla.
- [ ] Abrir un archivo con solo el "new 1" vacío abierto lo sustituye (comportamiento de `loadBufferIntoView`).
- [ ] Editar marca la pestaña como modificada; guardar la desmarca; **el undo de cada documento se conserva al cambiar de pestaña**; el cursor y el scroll se restauran por pestaña.
- [ ] Cerrar un documento modificado pregunta Guardar / No / Cancelar; Cancelar no cierra.
- [ ] La barra de estado muestra encoding y EOL correctos para los fixtures de la Fase 1.
- [ ] Manual: `./build/editor a.txt b.cpp` abre ambos; soltar archivos desde el gestor de archivos los abre.

### Fase 3 — Resaltado de sintaxis
**Contenido:** `LangRegistry` (parseo de `langs.xml`), `StyleSheet` (parseo de `stylers.xml`/tema, colores RGB, global override), tabla `_langNameInfoArray` portada, tabla de configuración por lenguaje (máscaras `LIST_*`, substyles, propiedades especiales de cpp/html/xml/js/php/json/ts), detección por extensión y por contenido, menú Lenguaje, selección de tema. En el primer arranque se copian los `*.model.xml` a `~/.config/<app>/`, como hace N++. **✅ Completada, ver [fase3.md](fase3.md).**
**Aceptación:**
- [ ] Test: los 96 `<Language>` de `langs.model.xml` y los 93 `<LexerType>` de `stylers.model.xml` se parsean sin errores; cada lenguaje tiene lexer (`CreateLexer` no nulo) o está en una lista documentada de no soportados.
- [ ] Test: en `int main() { return 0; }` con lenguaje C++, el estilo en `int` es el `styleID` de "TYPE WORD" o "INSTRUCTION WORD" según dónde esté la palabra en `langs.xml`, y su color de primer plano coincide con el de `stylers.xml`.
- [ ] Test: `foo.py` → Python, `Makefile` → Makefile, un archivo sin extensión con `#!/bin/bash` → Bash, `<?xml` → XML.
- [ ] Test: cambiar un color en `~/.config/<app>/stylers.xml` y recargar cambia el color en el editor.
- [ ] Manual: cargar `themes/Deep Black.xml` cambia todo el esquema; la fuente "Courier New" cae a una monoespaciada del sistema si no está instalada.

### Fase 4 — Buscar / reemplazar
**Contenido:** diálogo con pestañas Buscar / Reemplazar / Buscar en archivos (no modal, como en N++); modos normal, extendido y regex; mayúsculas, palabra completa, ciclo, dirección, ". incluye salto de línea"; reemplazar con referencias (`$1`, `\1`); reemplazar todo, contar. Buscar en archivos: directorio, filtros (`*.cpp *.h`, exclusiones `!*.min.js`), recursivo, ocultos; panel de resultados (lexer `searchResult`) con doble clic para ir al resultado; reemplazar en archivos. Mejora sobre N++: la búsqueda en archivos corre en un **hilo de trabajo** con su propio documento Scintilla sin vista, cancelable, y produce los mismos resultados. **✅ Completada, ver [fase4.md](fase4.md).**
**Aceptación:**
- [ ] Tabla de casos regex (≥ 25) que cubren lookbehind, `\R`, `^`/`$` por línea, `(?s)` y `(?-s)`, recursión `(?R)`, coincidencias vacías (`^`, `\b`) sin bucles infinitos, y backrefs en el reemplazo. Los resultados esperados se toman del comportamiento de N++ (las flags de `processFindNext`).
- [ ] Modo extendido: `\t`, `\n`, `\r`, `\0`, `\x41`, `é` se convierten como en `Searching::convertExtendedToString`.
- [ ] Buscar en archivos sobre `tests/fixtures/tree/` (anidado, con ocultos, binarios y varios encodings) da **exactamente** la lista esperada de (archivo, línea, texto), con y sin recursión ni ocultos.
- [ ] Cancelar a mitad de una búsqueda sobre 10 000 archivos termina en < 500 ms y la UI no se bloquea.
- [ ] Reemplazar en archivos conserva el encoding, el BOM y el EOL de cada archivo (se reutiliza el guardado de la Fase 1), comprobado con `cmp` contra los esperados.

### Fase 5 — Vista dividida y sesión
**Contenido:** `QSplitter` con dos parejas pestañas+editor; mover y clonar a la otra vista; girar la orientación; foco y vista activa; `session.xml` con el esquema de N++ (subconjunto), escrito al salir con copia de seguridad y leído al arrancar. **✅ Completada, ver [fase5.md](fase5.md).**
**Aceptación:**
- [ ] Clonar un documento: editar en una vista se refleja en la otra al instante, y cada vista mantiene su propio cursor.
- [ ] Mover la última pestaña de la vista secundaria la oculta (como `hideView`).
- [ ] Test de ida y vuelta: 2 archivos en la principal, 1 en la secundaria y 1 clonado, con cursores y selecciones distintos y lenguaje forzado en uno → guardar sesión → destruir y recrear `MainWindow` → estado **idéntico** (archivos y orden por vista, pestaña y vista activas, `startPos`/`endPos`/`firstVisibleLine`, lenguaje y encoding).
- [ ] Un archivo de la sesión que ya no existe se omite sin error; un `session.xml` corrupto recurre al `.bak`.
- [ ] Test: un `session.xml` escrito por Notepad++ (fixture) se carga con las rutas traducidas, al menos los campos del subconjunto.

### Fases posteriores al MVP

Pedidas después de terminar el MVP; cada una con el mismo método (estudiar el código de N++, criterios con tests, build sin warnings y un documento).

| Fase | Contenido | Estado |
|---|---|---|
| 6 — Seguridad de los datos | Cambios externos (`checkFileState`), copias "snapshot" de los cambios sin guardar con restauración en la sesión, copia al guardar (`.bak`) | ✅ [fase6.md](fase6.md) |
| 7 — Preferencias | Diálogo de preferencias guardado en `config.xml` con los nombres de N++ | ✅ [fase7.md](fase7.md) |
| 8 — Autocompletado y macros | Palabras del documento, `APIs/*.xml` y call tips; grabar/reproducir/guardar macros en `shortcuts.xml` | ✅ [fase8.md](fase8.md) |
| 9 — Impresión | Imprimir y exportar a PDF con los colores del tema (`SCI_FORMATRANGEFULL`) | ✅ [fase9.md](fase9.md) |
| 10 — Lenguajes del usuario | Cargar `userDefineLang.xml` de N++ con `LexUser` y diálogo para editarlos | ✅ [fase10.md](fase10.md) |
| 11 — Plugins | API nativa en C para `.so` (los DLL de Windows no pueden cargarse), menú Plugins y un plugin de ejemplo | ✅ [fase11.md](fase11.md) |
| 12 — Edición | Órdenes de edición de N++ que faltaban: líneas (ordenar, duplicadas, vacías), mayúsculas, comentarios, espacios/tabulaciones, marcadores, historial de cambios, etiquetas XML parejas, estilos de token, plegado y zoom | ✅ [fase12.md](fase12.md) |
| 13 — Python Script | Plugin de scripting con la API del PythonScript de N++ (CPython integrado, `editor` generado desde `Scintilla.iface`, consola acoplable, callbacks e hilos como el original) | ✅ [fase13.md](fase13.md) |
| 14 — Administrador de plugins | Plugins Admin de N++: lista `nppPluginList.json`, pestañas, instalar/actualizar/quitar/desactivar con SHA-256 y libzip; la lista oficial de N++ se consulta como incompatible | ✅ [fase14.md](fase14.md) |
| 15 — Plugins de N++ desde su código | Recetas que descargan el código original, lo verifican, le aplican el port (capa de compatibilidad Win32, parches, overlay), lo compilan y lo reempaquetan en local; MIME Tools y XML Tools | ✅ [fase15.md](fase15.md) |
| 16 — Internacionalización | Código en inglés y traducción completa al español con el sistema de Qt (plurales, traducciones de Qt), idioma del sistema o elegido en Preferencias, `NPPM_GETNATIVELANGFILENAME` para los plugins | ✅ [fase16.md](fase16.md) |
| 17 — Interfaz moderna | Fusion con paletas y hoja de estilos propias, modo claro/oscuro (DarkMode de N++) siguiendo al sistema con un tema por modo, barra de herramientas de N++ con iconos propios, pestañas planas, letra del sistema | ✅ [fase17.md](fase17.md) |
| 18 — Una sola instancia | Repositorio git; la segunda instancia pasa los archivos a la primera por un socket local (`-multiInst` y la preferencia de N++ para abrir otra) | ✅ [fase18.md](fase18.md) |
| 19 — Configurador de estilos | `WordStyleDlg`: tema, lenguaje, estilo, colores, fuente, Global override (ahora en `config.xml`), extensiones y palabras del usuario; vista previa y guardar el tema | ✅ [fase19.md](fase19.md) |
| 20 — Asignación de atajos | Shortcut Mapper: menú (por `IDM_*`), macros, plugins y 88 órdenes de Scintilla; `shortcuts.xml` de N++ | ✅ [fase20.md](fase20.md) |
| 21 — Editor de columnas | `ColumnEditorDlg` (Alt+C): texto o números en columna, con selección rectangular, varias selecciones o desde el cursor | ✅ [fase21.md](fase21.md) |
| 22 — Paneles | Lista de documentos, Mapa del documento, Lista de funciones (port de `functionParser.cpp` y los XML de N++) y Explorador de carpetas (en `session.xml`) | ✅ [fase22.md](fase22.md) |
| 23 — Temas de Edita | «Edita Light» y «Edita Dark», generados de `stylers.model.xml`, como temas de serie | ✅ [fase23.md](fase23.md) |
| 24 — AppImage portable | Generado en Ubuntu 22.04 (glibc 2.35) con Qt 6.8 oficial, con `unshare` + `chroot` y sin Docker | ✅ [fase24.md](fase24.md) |
| 25 — XML Tools completo | Las 29 órdenes del original: errores (anotaciones y navegación), cierre de etiquetas, tipo XML automático, XXE, archivos enormes, todos los archivos, tokenizar, opciones y depuración | ✅ [fase25.md](fase25.md) |
| 26 — MarkdownViewer++ | Port nativo del plugin de N++ (C#/.NET): panel con la vista previa, sincronización, exportar a HTML y PDF, imprimir, portapapeles, opciones en su `.ini`; md4c en `third_party` | ✅ [fase26.md](fase26.md) |
| 27 — Paleta de órdenes | Órdenes (`>`), archivos (abiertos, recientes y carpetas de trabajo en otro hilo), símbolos (`@`) y líneas (`:`), con búsqueda difusa sin acentos; no existe en N++ | ✅ [fase27.md](fase27.md) |
| 28 — Git y marcas en la barra | Diferencias con HEAD (Myers) en un margen, con aviso de las líneas originales y navegación; marcas de Git, marcadores, búsquedas y cursor en la barra de desplazamiento; no existe en N++ | ✅ [fase28.md](fase28.md) |
| 29 — Mejoras visuales | Iconos por tipo de archivo, vista previa de colores, número de línea y guía del bloque actuales, seis temas modernos, barra de avisos; no existen en N++ | ✅ [fase29.md](fase29.md) |
| 30 — Página de inicio | Mientras el único documento es uno nuevo y vacío: empezar, recientes, apariencia y atajos; escribir pasa al documento; no existe en N++ | ✅ [fase30.md](fase30.md) |
| 31 — Barra de estado y paréntesis | Campos que se pulsan con listas con buscador, sangría por documento, paréntesis por colores, fuentes de kdeglobals cuando Qt no las entiende | ✅ [fase31.md](fase31.md) |
| 32 — Ruta de navegación y encabezado fijo | Barra con carpetas, archivo y símbolos (Lista de funciones y plegado); encabezados de los bloques que contienen a la primera línea visible, dibujados con los estilos del editor | ✅ [fase32.md](fase32.md) |
| 33 — Mapa del documento mejorado y buscar en línea | Margen de cambios de Git y marcadores en el mapa, búsquedas con relleno, zona visible con veladura; barra flotante de búsqueda con el mismo motor que el diálogo | ✅ [fase33.md](fase33.md) |
| 34 — Probador de expresiones regulares | Panel con texto de prueba, coincidencias y grupos (posiciones guardadas por la regex Boost), vista previa del reemplazo y referencia rápida | ✅ [fase34.md](fase34.md) |
| 35 — Terminal integrada | libvterm (MIT) para la emulación, forkpty para la shell, vista propia con historial, selección, ratón y tema del editor; panel con pestañas | ✅ [fase35.md](fase35.md) |
| 36 — Servidores de lenguaje (1) | Cliente LSP 3.17 (JSON-RPC, cola, UTF-8/UTF-16), 27 servidores conocidos, sincronización, diagnósticos, panel Problemas, autocompletado con fragmentos y hover | ✅ [fase36.md](fase36.md) |
| 37 — Servidores de lenguaje (2) | Definición, referencias en el panel de resultados, renombrar (WorkspaceEdit), formato y ayuda de parámetros | ✅ [fase37.md](fase37.md) |
| 38 — macOS | Código portable (forkpty/proc_pidinfo, ⌘ y Control en la terminal, rutas del .app, QFileOpenEvent), paquete Edita.app con Info.plist, .dmg universal con GitHub Actions | ✅ [fase38.md](fase38.md) |
| 39 — Comparar | Myers por líneas y por caracteres, alineación con anotaciones, marcadores de fondo, desplazamiento sincronizado; con la otra vista, lo guardado o HEAD | ✅ [fase39.md](fase39.md) |
| 40 — Git en el explorador y blame | git status --porcelain en segundo plano con estados propagados a carpetas; git blame --contents con anotación de fin de línea, margen de texto por antigüedad y git show | ✅ [fase40.md](fase40.md) |
| 41 — Fragmentos | Sintaxis de VS Code/LSP, archivos JSON de VS Code (de Edita y del usuario), Tab con marcadores y espejos en varias selecciones, variables, lista para insertar, también para LSP | ✅ [fase41.md](fase41.md) |
| 42 — Servidores de lenguaje (3) | codeAction con resolve y executeCommand, bombilla en el margen, workspace/symbol mientras se escribe, inlayHint en anotaciones de fin de línea compartidas con blame | ✅ [fase42.md](fase42.md) |
| 43 — Manual de usuario (1) | Visor dentro de la aplicación (F1: índice, búsqueda sin acentos, historial, colores del tema), capítulos en Markdown en inglés y español con las órdenes y atajos reales, capítulos 1-5 | ✅ [fase43.md](fase43.md) |
| 44 — Manual de usuario (2) | Capítulos 6-14 y 16 en inglés y español: lenguajes y temas, autocompletado y fragmentos, servidores de lenguaje, Git, comparar, terminal, macros, plugins, preferencias y atajos, solución de problemas | ✅ [fase44.md](fase44.md) |
| 45 — Manual de usuario (3) | Capturas automáticas en los dos idiomas, tabla de atajos generada desde los menús, prueba de que cada orden de los menús está en el manual; corrige el choque de los marcadores de comparar y la bombilla con los del historial de cambios | ✅ [fase45.md](fase45.md) |
| 46 — Pestaña Marcar | Marcar todo con «Find Mark Style», marcador en la línea, borrar en cada búsqueda, en la selección, borrar marcas, copiar el texto marcado; Buscar › Marcar… (Ctrl+M) y Copiar el texto con estilo | ✅ [fase46.md](fase46.md) |
| 47 — Sesiones con nombre | Archivo › Cargar una sesión / Guardar la sesión (con las carpetas del explorador), extensión de las sesiones y --openSession | ✅ [fase47.md](fase47.md) |
| 48 — Menú Ejecutar | Ejecutar… (F5) con variables $(…), órdenes guardadas con nombre y atajo en shortcuts.xml (<UserDefinedCommands>), las tres de N++ y su pestaña en la Asignación de atajos | ✅ [fase48.md](fase48.md) |
| 49 — Ocultar líneas | Ver › Ocultar líneas (Alt+H) con las marcas 18/19 de N++, unir secciones, mostrar con un clic, restaurar al cambiar de documento y al desplegar | ✅ [fase49.md](fase49.md) |
| 50 — Menú Ventana | Ordenar las pestañas (nombre, ruta, tipo, tamaño, fecha), la lista de documentos de la vista en el menú y el diálogo Ventanas (activar, guardar, cerrar varios, ordenar las pestañas) | ✅ [fase50.md](fase50.md) |
| 51 — Capa de compatibilidad v2 (1) | Modo Unicode para los plugins de N++ (TCHAR = wchar_t, conversión de FuncItem, getName y NPPM_* con cadenas), Win32 sin ventanas (archivos, .ini, conversiones, printf de MSVC, CRT, shlwapi, strsafe, módulos, portapapeles, ShellExecute) y corrección de los #include de Windows en las recetas | ✅ [fase51.md](fase51.md) |
| 52 — Capa de compatibilidad v2 (2) | Ventanas de Win32 sobre Qt: controles estándar y sus notificaciones, clases registradas, subclassing, diálogos sin .rc, paneles acoplables con tTbData y DMN_CLOSE, temporizadores, PostMessage, menús emergentes, monitores, GDI sin dibujo; hilos y eventos, FormatMessage, SCI_GETTEXTRANGE | ✅ [fase52.md](fase52.md) |
| 53 — Capa de compatibilidad v2 (3) | edita_rc (diálogos, menús y cadenas de los .rc en el formato binario de Windows), plantillas DLGTEMPLATE(EX) con unidades de diálogo, diálogos modales, LoadMenu/LoadString, SetWindowSubclass, diálogos comunes sobre Qt, CreateProcess con tuberías, MENUITEMINFO | ✅ [fase53.md](fase53.md) |
| 54 — Recetas del catálogo | Las recetas de siete plugins de N++ en edita-plugins (Reverse Lines, OpenHost, Select 'N' Launch, Simplify JSON, TidyText, Auto Detect Indention, SQL Column Highlighter), `--build-recipe` y `--check-plugin`, fuentes adicionales (submódulos), licencia del paquete y prueba declarada en la receta | ✅ [fase54.md](fase54.md) |
| 55 — Catálogo: CI y lista firmada | Release continuo del AppImage, paquetes reproducibles (`-ffile-prefix-map`, sin RUNPATH, `SOURCE_DATE_EPOCH`), CI de edita-plugins que compila, prueba y publica los paquetes y `plugins.json` firmada (Ed25519, formato minisign), binarios solo con licencia compatible con la GPL-3 | ✅ [fase55.md](fase55.md) |
| 56 — El administrador usa el catálogo | core/Minisign (Ed25519 y BLAKE2b con OpenSSL), core/RemoteCatalog (firma, sin volver a listas anteriores, binarios según arquitectura, API y Qt, caché comprobada), descarga sin bloquear el diálogo, recetas de `recipes.zip` | ✅ [fase56.md](fase56.md) |
| 57 — Pruebas intermitentes | `tst_pythonscript` (esperar a que no haya script antes de cada envío asíncrono: el aviso modal) y `tst_terminal` (lo pegado con `dash`), reproducidas bajo carga; Stop Script solo lanza el `KeyboardInterrupt` dentro del script (`_npp.run_job`) | ✅ [fase57.md](fase57.md) |
| 58 — Capa de compatibilidad v2 (4) | Controles comunes (`SysTabControl32`, `SysListView32`, `SysTreeView32`, progreso, deslizador, tooltips) con sus mensajes, macros y notificaciones; bucles de mensajes propios; `WM_PAINT` y GDI de dibujo sobre `QPainter` con DC en memoria y `BitBlt`; `RECT`; macros de `windowsx.h`. Auditoría: A 10, B1 4, B2 93 | ✅ [fase58.md](fase58.md) |
| 59 — MIME Tools y XML Tools al catálogo | Sus recetas pasan a edita-plugins (licencia, prueba, binario); `data/plugins/recipes` desaparece; la prueba a fondo del port de XML Tools lee las recetas de `../edita-plugins` | ✅ [fase59.md](fase59.md) |
| 60 — Ocho plugins más | SelectQuotedText, Indent By Fold, NppStripIpAndHost, ElasticTabstops, MZC8051, Datamodder SQL Formatter, NppCrossCheck, Pork to Sausage; `SysLink`, ATL (`atlconv.h`), `ShellExecuteEx`, `PathCch*`, eventos y mutex con nombre, `__ImageBase`, `BFFCALLBACK`; recetas con `recode`, `package-files` y `before` | ✅ [fase60.md](fase60.md) |
| 61 — Sin la lista de N++ | El administrador ya no descarga la lista oficial de Notepad++ (sus DLL salían como incompatibles); Incompatibles muestra solo lo instalado que no carga | ✅ [fase61.md](fase61.md) |
| 62 — Beta pública | Versión 0.9.0-beta.1 (`EDITA_VERSION_SUFFIX`; `kAppVersionNumber` para los plugins), Ayuda › Reportar un problema (core/IssueReport), plantillas de issues, PROBAR.md, notas de la versión y release de la etiqueta como la última | ✅ [fase62.md](fase62.md) |
| 63 — Lexers de plugins | syntax/ExternalLexers (CreateLexer, XML del plugin, detección, guardar estilos en su XML), `LangType::External` con nombre en el documento, menú Lenguaje, mensajes `L_EXTERNAL`+índice; SDK: `EXPORTS` (.def → version script), `msvc_crt.h`, `GetStdHandle`, `GetModuleHandleEx`; recetas: `languages` y `expect-styles`. HLASM Lexer y OCaml Lexer | ✅ [fase63.md](fase63.md) |
| 64 — Aviso de versión nueva | core/UpdateCheck (SemVer con etapas, `releases/latest` de GitHub, `noUpdate` de config.xml como N++), Ayuda › Buscar actualizaciones, comprobación al arrancar cada `intervalDays` (1 en beta, 15 en estable), Preferencias › Varios, opción `EDITA_UPDATE_CHECK` para las distribuciones | ✅ [fase64.md](fase64.md) |
| 65 — Kotlin y Delphi | Kotlin preinstalado (UDL claro y oscuro, `tools/make-kotlin-udl.py`), Pascal/Delphi (extensiones, `//`, palabras), `updateLangsFromModel` (updateLangXml de N++), parche 0007 de LexUser (plegado tras `*/`), `import-third-party.sh` ya no borra `data/` | ✅ [fase65.md](fase65.md) |
| 66 — Reporte de fallos | core/CrashReport (manejadores de señales con pila aparte, traza con `backtrace_symbols_fd`, reporte en `crash/last-crash.txt`), aviso al volver a abrir con Reportar/Copiar/Descartar, `formUrl` con más campos y todo codificado | ✅ [fase66.md](fase66.md) |
| 67 — Ver y Pestañas | Pestañas fijadas (alfiler, zona propia, sesión), colores de pestaña, Ver › Pestaña (ir a N, mover), Archivo › Cerrar varios documentos, siempre visible, pantalla completa, Post-It, desplazamiento sincronizado | ✅ [fase67.md](fase67.md) |
| 68 — Edición y Herramientas | Insertar fecha y hora (core/DateTimeFormat, `insertDateTime`), Copiar al portapapeles, selección múltiple, Resumen, Seguimiento (tail -f), menú Herramientas (ui/HashDialog), Información de depuración, `Prompter::inform`, IDM_* de las fases 67 y 68 | ✅ [fase68.md](fase68.md) |
| 69 — Archivo y Sobre la selección | Renombrar (`DocumentManager::moveFile`, o la pestaña), Mover a la papelera, Abrir con la aplicación predeterminada, Abrir la carpeta contenedora; Editar › Sobre la selección (core/OnSelection: abrir la ruta, tapar, buscar en internet + página Buscador), panel de caracteres e historial del portapapeles (ui/EditPanels), `NPPN_FILE*RENAME*`/`*DELETE*` | ✅ [fase69.md](fase69.md) |
| 70 — Páginas de Preferencias | Barra de herramientas, Lenguaje (`langsExcluded`, menú rehecho), Delimitadores (`SCI_SETWORDCHARS` por documento, Ctrl + doble clic con `delimiterRange`), Rendimiento (`largeFileRestriction`), Nube y enlaces (`cloud/choice`, `paths::baseConfigDir`, ui/UrlLinks con `URL_INDIC` 8; fragmentos al 30) | ✅ [fase70.md](fase70.md) |
| 71 — Importar y menú contextual | Configuración › Importar plugins y temas, `contextMenu.xml` (core/ContextMenuXml, `NppCommandNames.inc` de english.xml, `EditorView::setContextMenuHandler`), Editar el menú contextual, Macro › Modificar atajo/Borrar macro | ✅ [fase71.md](fase71.md) |
| 72 — Dar formato | core/Formatters (herramientas por lenguaje, `runFormatter`), `replaceChangedLines` con LineDiff, Dar formato con herramienta y luego servidor, al guardar, Preferencias › Formato | ✅ [fase72.md](fase72.md) |
| 73 — Ortografía | core/SpellChecker (Hunspell opcional, diccionarios del sistema, personal, iconv), `wordsToCheck`, ui/SpellCheck (indicador 20, estilos de comentario y cadena), sugerencias en el clic derecho, Ver › Revisar la ortografía, Preferencias › Ortografía | ✅ [fase73.md](fase73.md) |
| 74 — Órdenes cortas de N++ | Sangría, Begin/End Select (`EditorView::beginOrEndSelect`), solo lectura para todos, NPC y caracteres de control (`ui/NonPrintingChars.inc`), `ui/FindCharsDialog` + `findCharInRange`, órdenes solo de atajo, core/CommandLine y Ayuda | ✅ [fase74.md](fase74.md) |
| 75 — Otra ventana, pegado especial, menú de pestañas | `newInstanceArguments` y `-l` (core/CommandLine, `InstanceRequest::language`), `openInNewInstance` con `setInstanceLauncher`, Editar › Pegado especial (HTML/RTF, binario con `application/x-edita-binary`), `tabContextMenu.xml` (`ContextMenuKind::Tab`, `fillMenuFromXml`, `data/tabContextMenu.xml`) | ✅ [fase75.md](fase75.md) |
| 76 — Asociación de archivos y paquetes | core/FileAssociation (`mimeapps.list` con el programa de antes, tipos propios en `mime/packages` con update-mime-database, `edita.desktop` propio del AppImage y `refreshLauncher`), Preferencias › Asociación de archivos (RegExtDlg), `packaging/deb/build-deb.sh` (el AppDir en `/opt/edita`, `dpkg-shlibdeps`), `packaging/aur/PKGBUILD` | ✅ [fase76.md](fase76.md) |
| 77 — Rendimiento con archivos grandes | Parche 0008 (caché de expresiones compiladas en `BoostRegexSearch`), `isInZones` con búsqueda binaria, `MainWindow::functionsOf` (símbolos por documento: lenguaje, longitud e historial de deshacer) para la ruta, la Lista de funciones y la paleta, `FunctionListPanel::setSource` sin reanalizar el mismo documento, `getWordArray` sin expresión regular, `tst_perf` con 200 000 funciones | ✅ [fase77.md](fase77.md) |
| 78 — Al día con N++ 8.9.9 | `import-third-party.sh` (Scintilla 5.6.9, Lexilla 5.5.5, boost 1.92, `functionList/`; parches con rutas desde la raíz), `highlightFindMatches` con `kIndicatorFindDialog` 30 y `findDlgHighlightMatches`, `replaceNext(…, stopAfterReplace)` con `replaceStopsWithoutFindingNext`, `lexer.r.escape.sequence`, `EditorView::updateWhitespaceSize` | ✅ [fase78.md](fase78.md) |
| 79 — Aviso de actualizaciones estable | `update_check::parseReleases` (lista `releases?per_page=30`; sin betas, borradores ni `continuous` en una versión estable), `migratedUpdateInterval` con `<GUIConfig name="noUpdate" editaPrerelease>` | ✅ [fase79.md](fase79.md) |
| 80 — Sin avisos de beta y capturas nuevas | README, PROBAR.md (`#testing-edita`) y la plantilla de issues sin «beta»; `edita_readme_images` y `edita_manual_images` regeneradas; `finddialog.png` en `manual_screenshots` | ✅ [fase80.md](fase80.md) |
| 81 — Pulido de la interfaz | `actionGoToDefinition` en Alt+F12 (F12 era ambiguo con Post-It), letras de acceso de los menús, plural de «time(s)» en RunMacroDlg, `modeColumn` en FindReplaceDialog, enlace en Acerca de; `tst_uipolish` | ✅ [fase81.md](fase81.md) |
| 82 — La API de plugins de la 1.x | `Notepad_plus_msgs.h` (números estables, `_DEPRECATED`, mensaje desconocido → 0, `NPPM_GETNPPVERSION`); promesa en `docs/plugins.md` y `edita_plugin.h`; `tst_pluginapi` | ✅ [fase82.md](fase82.md) |
| 83 — Historial local | `Notepad_plus::doSave` y `BackupFeature` (`.bak` simple o detallado, sin interfaz); `core/LocalHistory`, `LocalHistoryPanel`, `compareWithBytes`; `tst_localhistory` | ✅ [fase83.md](fase83.md) |
| 84 — Tareas del proyecto | `RunDlg` (F5, sin salida) y el plugin NppExec (consola y filtros a mano); `core/Tasks`, `ui/TaskRunner`, `ui/TaskOutputPanel`, diagnósticos de tareas en Problemas; `tst_tasks` | ✅ [fase84.md](fase84.md) |
| 85 — Git desde el margen | N++ no tiene Git (GitSCM abre TortoiseGit); `core/GitHunks`, `revertGitHunk`, `stageGitHunk` (índice + `hash-object` + `update-index`), `GitCommitPanel`; `tst_githunks` | ✅ [fase85.md](fase85.md) |
| 86 — .rpm y arm64 | N++ solo publica para Windows (instalador NSIS y zip); `packaging/rpm/build-rpm.sh`, arquitectura con `uname -m`, CI con runners x86_64 y arm64 e instalación en Fedora y Debian | ✅ [fase86.md](fase86.md) |
| 87 — Más plugins de N++ | Ranking de descargas de la lista oficial; winver, `GetIconInfo`, uxtheme, `itoa`/`ltoa`, `CXX_STANDARD` en el SDK; recetas de JSON Viewer, Npp Converter y NppExport | ✅ [fase87.md](fase87.md) |
| 88 — Detector de secretos | Ningún plugin de N++ lo hace; `plugins/SecretScanner` (24 reglas, entropía, marcadores de permiso), `edita_plugin_before_commit` en la API; `tst_secretscanner` | ✅ [fase88.md](fase88.md) |
| 89 — Editor hexadecimal | HEX-Editor 0.9.14 (vista de lista dibujada por el plugin: no se porta); `plugins/EditaHex` (`HexBuffer`, `HexView`); `tst_hexeditor` | ✅ [fase89.md](fase89.md) |
| 90 — FTP y SFTP | NppFTP 0.30.23 (sockets de Windows, OLE y una biblioteca FTP con licencia no compatible con la GPL: no se porta); `plugins/EditaFTP` sobre ssh/sftp y curl, sin moc, en el catálogo y no en los paquetes; `tst_editaftp` | ✅ [fase90.md](fase90.md) |
| 91 — Acerca de Edita | `AboutDlg` de N++ (versión con la arquitectura, compilación, licencia); `core/AboutInfo`, `ui/AboutDialog` con componentes y licencias, versión nueva, enlaces y copiar; `tst_about` | ✅ [fase91.md](fase91.md) |
| 92 — Plugins para arm64 | `nppPluginList` de N++ (un zip por arquitectura en cada entrada); CI del catálogo en x86_64 y arm64, `plugins-linux-aarch64.json`, `remote_catalog::settings(dir, arch)` con respaldo a `plugins.json`; `tst_catalog`, `tst_pluginsadmin` | ✅ [fase92.md](fase92.md) |
| 93 — Sanitizers en la CI | `EDITA_SANITIZE`, trabajo `sanitizers` (ASan + UBSan) que bloquea la publicación; corregidos `SnippetController::eventFilter` (downcast durante la destrucción), uchardet `nsSMState` (parche 0009) y una carrera en `tst_lsp` | ✅ [fase93.md](fase93.md) |
| 94 — Paneles: sitio y tamaño | `DockingManager` de N++ (`<GUIConfig name="DockingManager">`); `saveState`/`restoreState` en `EditaDockState`, `restoreDockWidget` para los paneles de plugins | ✅ [fase94.md](fase94.md) |
| 95 — F1 contextual | N++: F1 es Acerca de, sin ayuda contextual; `Manual::placeOf` (la primera cita de cada orden), `ui/ContextHelp` (28 diálogos y paneles), `HelpKeyFilter` para los diálogos, manual modal sobre un diálogo modal | ✅ [fase95.md](fase95.md) |
| 96 — Panel TODO | N++ no lo trae (plugins aparte); `core/TodoScan`, `ui/TodoPanel` con alcance documento o carpetas (en otro hilo, con el texto sin guardar); `tst_todo` | ✅ [fase96.md](fase96.md) |
| 97 — Filtro de carpetas | Folder as Workspace de N++ no tiene filtro; campo Filtrar (palabras en la ruta o comodines), recorrido en otro hilo, árbol filtrado con los mismos elementos y el de antes al vaciar | ✅ [fase97.md](fase97.md) |
| 98 — Historial de Git | N++ sin Git integrado; pestaña Historial: `git log` (repositorio o `--follow` del archivo), archivos por commit con renombrados, diff de solo lectura; `tst_githistory` | ✅ [fase98.md](fase98.md) |
| 99 — Herramientas de CSV | N++ sin nada para CSV; `core/CsvTable` (separador, campos RFC 4180, alinear, compactar, ordenar con encabezado), `ui/CsvColumns` (un color por columna, solo lo visible), Editar › CSV; `tst_csv` | ✅ [fase99.md](fase99.md) |
| 100 — JSON y YAML | N++ solo colorea (JSON Viewer: solo JSON); `core/StructuredData` (analizadores propios en orden, errores con línea y columna, formatear, `toYaml`, `pathAt`), Editar › JSON/YAML; `tst_structured` | ✅ [fase100.md](fase100.md) |
| 101 — Revisión de errores | Barra de estado y panel de tareas acotados (no ensanchan la ventana), `kMaxDiffEdits`, commit e historial de Git sin esperar, TODO en otro hilo en documentos grandes, cadenas de enlaces al guardar, grupos del menú de temas | ✅ [fase101.md](fase101.md) |
| 102 — Al día con N++ (noviembre) | N++ 8.9.9.1 y 25 cambios posteriores; `USERLITERAL` (25) en el modelo y los temas, `updateStylesFromModel` (`updateStylesXml`), `reselectLines` (recortar, ordenar, tabuladores sin mover la vista), `EditorPane::reorder` con las fijadas primero | ✅ [fase102.md](fase102.md) |
| 103 — Ajuste de línea por documento | N++ c3ed07bda y 10 cambios más; `Buffer::wordWrap`, `setCurrentWordWrap`, `wordWrap` en la sesión, `bash.xml` y Deep Black de N++, `DocTabBar::stateOf` con `Monitoring` | ✅ [fase103.md](fase103.md) |
| 104 — AppStream | `resources/edita.metainfo.xml.in` → `io.github.alktrip.Edita.metainfo.xml`, `EDITA_DESKTOP_ID` y `kDesktopId`, `LDAI_NO_APPSTREAM` en el AppImage; `tst_metainfo` | ✅ [fase104.md](fase104.md) |
| 105 — Puente de Flatpak | `core/Sandbox` (`isFlatpak`, `hostLauncher`, `createBridge`, `setup`), terminal con `host-spawn`, diccionarios de `/run/host`, asociaciones y recetas desactivadas en Flatpak; `tst_sandbox` | ✅ [fase105.md](fase105.md) |
| 106 — Paquete Flatpak | `packaging/flatpak` (manifiesto KDE 6.11 con libzip y host-spawn, `build.sh`, guía de Flathub), `.github/workflows/flatpak.yml`; probado en sandbox: puente, terminal, 21 plugins del catálogo | ✅ [fase106.md](fase106.md) |
| 107 — Página del proyecto | `site/` (inglés y español, claro y oscuro, móvil), `packaging/site/assemble.sh`, `.github/workflows/pages.yml` | ✅ [fase107.md](fase107.md) |
| 108 — Marca y confianza | No afiliación (README, Acerca de, AppStream, web), eslogan y alcance, README.es.md rehecho, comparación ampliada, congelación y criterio de la 1.0, `test-report.yml`, sección de IA en CONTRIBUTING, `SECURITY.md` | ✅ [fase108.md](fase108.md) |
| 109 — Snap | `snap/snapcraft.yaml` (core24, classic, envuelve el AppImage), `sandbox::isSnap`/`isStorePackage`/`updateCheckEnabled`, trabajo `snap` en la CI de Linux | ✅ [fase109.md](fase109.md) |
| 110 — AM | `packaging/am` (scripts de AM para x86_64 y aarch64 desde su plantilla, con `releases/latest`), probados en Ubuntu 22.04 | ✅ [fase110.md](fase110.md) |
| 111 — Aceptación | `tests/acceptance` (acceptance.py en Python Script, run.sh con Xvfb y Openbox), trabajo `aceptacion` en 7 distribuciones; `actionForCommand` con las órdenes no grabables y 42019; manual sin macOS | ✅ [fase111.md](fase111.md) |
| 112 — Snap estricto | `packaging/snap-strict` (variante estricta edita-strict, probe.sh dentro del perfil de AppArmor), workflow `snap-strict.yml` en Ubuntu 24.04: la shell, git, make, gcc y clangd no existen; AppArmor deniega ~/.local/bin, ~/.gitconfig y hostfs | ✅ [fase112.md](fase112.md) |
| 113 — Snap manual | classic rechazado por la tienda (2026-12-03); trabajo `snap` de `linux.yml` pasa a `snap.yml` (solo a mano, con el release continuo, sin subir); `snap-strict.yml` solo a mano | ✅ [fase113.md](fase113.md) |
| 114 — Desde Notepad++ | README y página: «¿Vienes de Notepad++?» (atajos, traer configuración, plugins, lo que falta); GIF `tools/demo` (Xvfb + Python Script + ffmpeg); Discussions; criterio 1.0 con las pruebas de aceptación | ✅ [fase114.md](fase114.md) |
| 115 — Al día con N++ (dic.) | 12 commits hasta fa3c58a54: autocompletado de rutas con SC_ORDER_CUSTOM (CJK, acentos, `_`), autocompletado de funciones sin coincidencias no muestra lista, fcST en 20 temas; prueba de foco con clic central | ✅ [fase115.md](fase115.md) |
| 116 — Aceptación obligatoria | `publicar` de `linux.yml` espera a `aceptacion` (7 distribuciones) | ✅ [fase116.md](fase116.md) |
| 117 — Robustez | Fuzzing por mutación de los lectores (`tst_robustness`); desbordamiento de tabstops en snippets | ✅ [fase117.md](fase117.md) |
| 118 — Fuzzing nocturno | `fuzzing.yml` diario con ASan/UBSan, 20 000 variantes, issue automático | ✅ [fase118.md](fase118.md) |
| 119 — Preparar la 1.0 | Notas y metainfo de `release/1.0.0` desde la rc 8; lista del lanzamiento | ✅ [fase119.md](fase119.md) |
| 122 — libexpat con Python | El paquete lleva el libexpat que necesita su libpython (Debian 12, Fedora 41) | ✅ [fase122.md](fase122.md) |
| 123 — UDL antes que el incluido en la sesión | Un lenguaje del usuario con el nombre de uno incluido se restaura como UDL (N++ #18755) | ✅ [fase123.md](fase123.md) |
| 126 — Lista de funciones con `mainExpr` vacío | `classParse` no busca con una expresión vacía; protección, porque el cargador ya ignoraba ese `<classRange>` (N++ fe922d8ae) | ✅ [fase126.md](fase126.md) |
| 127 — Preparar la 1.0.1 | Versión, notas y metainfo de `release/1.0.1`; revisión de los arreglos de N++ desde la base | ✅ [fase127.md](fase127.md) |
| 128 — macOS, otra vez en marcha | AGL, la capa Win32 y el SDK de plugins en macOS; `build-deps.sh` (OpenSSL, libzip y Hunspell universales); CI en arm64 e Intel | ✅ [fase128.md](fase128.md) |

---

## 6. Riesgos y cómo se mitigan

| Riesgo | Mitigación |
|---|---|
| `ScintillaEditBase` con Qt 6.12 y `core5compat` (usa `QTextCodec` en `PlatQt.cpp`) | Se valida en la Fase 0. Si falla, un parche mínimo local documentado en `third_party/PATCHES.md` |
| IME / métodos de entrada en Wayland | Prueba manual en la Fase 0 (KDE/GNOME); `ScintillaQt` implementa `inputMethodEvent` |
| Codepages de Windows ↔ iconv | Tabla explícita derivada de `EncodingMapper.cpp` con test por cada entrada |
| Fuentes de Windows en `stylers.xml` (Courier New, Consolas) | Alias a `monospace` vía `QFontDatabase` si no existen (equivale a `isInFontList`) |
| `wchar_t` en todo el código de N++ | Al portar: UTF-8 en el núcleo, `QString` solo en la UI |
| Licencias | GPLv3 en el proyecto; se conservan las cabeceras de copyright de los archivos derivados, y NOTICE con Scintilla/Lexilla (licencia tipo HPND), Boost (BSL-1.0), uchardet (MPL-1.1/GPL/LGPL) y pugixml (MIT) |

---

## 7. Decisiones (tomadas al iniciar la Fase 0)

1. **Componente de edición:** Scintilla 5 `ScintillaEditBase` + Lexilla + boostregex de la referencia.
2. **Nombre:** `Edita` (binario `edita`, configuración en `~/.config/edita/`, configurable con `EDITA_APP_ID`).
3. **`session.xml`:** compatible con el esquema de Notepad++.
4. **Tests:** QtTest en lugar de Catch2 (sin dependencias extra). pugixml se toma de la copia de N++.

Detalle y hallazgos en [fase0.md](fase0.md).
