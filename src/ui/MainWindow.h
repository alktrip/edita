// This file is part of Edita.
// Copyright (C) 2026 Edita contributors
//
// Edita is derived from Notepad++ (Copyright (C) Don HO and Notepad++ team).
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program. If not, see <https://www.gnu.org/licenses/>.

#pragma once

#include "core/StructuredData.h"

#include "lsp/LspServers.h"

#include "core/ContextMenuXml.h"
#include "core/Encoding.h"
#include "core/Eol.h"
#include "core/LineOperations.h"
#include "core/Macro.h"
#include "core/Preferences.h"
#include "core/Session.h"
#include "core/Tasks.h"
#include "core/UserCommands.h"
#include "doc/Buffer.h"
#include "doc/DocumentManager.h"
#include "search/SearchEngine.h"
#include "syntax/SyntaxManager.h"
#include "ui/FunctionParser.h"
#include "ui/CommandPalette.h"
#include "ui/EditCommands.h"
#include "ui/FindReplaceDialog.h"
#include "ui/LspManager.h"
#include "ui/NppImport.h"
#include "ui/ManualWindow.h"
#include "ui/WindowsDialog.h"
#include "ui/PluginsAdminDialog.h"
#include "ui/Shortcuts.h"

#include <edita_plugin.h>

#include <QCryptographicHash>
#include <QDesktopServices>
#include <QFile>
#include <QIcon>
#include <QMainWindow>
#include <QNetworkReply> // QPointer<QNetworkReply>: con Qt 6.8 hace falta el tipo completo
#include <QPointer>
#include <QSet>
#include <QUrl>

#include <array>

#include <atomic>
#include <functional>
#include <map>
#include <memory>
#include <optional>

class QActionGroup;
class QDate;
class QNetworkAccessManager;
class QProcess;
class QDockWidget;
class QJsonObject;
class QFileSystemWatcher;
class QMenu;
class QSplitter;
class QStackedWidget;
class QThread;
class QToolBar;
class QDockWidget;

namespace edita {
struct InstanceRequest;
class DocumentListPanel;
class CharacterPanel;
class SpellChecker;
class ClipboardHistoryPanel;
class DocumentMapPanel;
class RegexTesterPanel;
class TerminalPanel;
class LspManager;
class CompareSession;
class GitStatus;
class GitBlame;
class SnippetLibrary;
class SnippetController;
class ProblemsPanel;
class TodoPanel;
class LocalHistory;
class LocalHistoryPanel;
class TaskOutputPanel;
class GitCommitPanel;
class TaskRunner;
class FileBrowserPanel;
class FunctionListPanel;
class FunctionParsers;
class ColorPreview;
class GitChanges;
class NotificationBar;
class QuickPicker;
class RainbowBrackets;
class CsvColumns;
class Breadcrumbs;
class StickyScroll;
class FindBar;
class WelcomePage;
class RunDialog;
class ScrollBarMarks;
}
class QPagedPaintDevice;
class QTimer;
class ScintillaEditBase;

namespace edita {

struct FileSearchRequest;
class DocStatusBar;
class EditorPane;
class FileSearchJob;
class SearchResultsPanel;
class EditorView;
class Prompter;
class AutoCompletion;
class PluginManager;

// Ventana principal. Port de la lógica de Notepad_plus (NppIO.cpp, NppCommands.cpp):
// abrir, guardar, cerrar, codificación y fin de línea. Las preguntas al usuario
// pasan por un Prompter para que los tests las contesten.
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

    // El ícono de Edita (resources/icons, incluido en el binario) en todos sus tamaños
    static QIcon applicationIcon();

    void setPrompter(std::unique_ptr<Prompter> prompter);
    // Abre una dirección en el navegador (QDesktopServices); las pruebas ponen la suya
    void setUrlOpener(std::function<bool(const QUrl&)> opener) { _openUrl = std::move(opener); }
    // Ayuda › Buscar actualizaciones (manual: aunque no toque y aunque se haya omitido esa
    // versión, y dice también si no hay nada nuevo) o al arrancar, cada intervalDays días.
    // Sin bloquear: el resultado sale en la barra de avisos
    void checkForUpdates(bool manual);
    bool isCheckingForUpdates() const { return _updateReply != nullptr; }
    // Ayuda › Acerca de Edita (fase 91; ui/AboutDialog)
    void showAbout();
    // La versión del estado de los paneles que se guarda (saveState); al cambiar los paneles de
    // forma incompatible, se sube y el estado anterior se ignora
    static constexpr int kDockStateVersion = 1;
    // Al arrancar, si toca (Preferences::updateOnStartup, cada updateIntervalDays días)
    void checkForUpdatesIfDue(const QDate& today);
    // Si la vez anterior Edita se cerró por un fallo (crash_report), lo dice en la barra de
    // avisos y ofrece reportarlo, copiarlo o descartarlo. Devuelve si había uno
    bool offerCrashReport(const QString& directory);
    // El formulario de GitHub con el reporte de un fallo (versión, sistema, señal y traza)
    QUrl crashReportUrl(const QString& report) const;
    // Ayuda › Reportar un problema: el formulario de GitHub con la versión y el sistema
    QUrl issueReportUrl() const;

    DocumentManager& documents() { return _documents; }
    SyntaxManager& syntax() { return _syntax; }
    // Vista activa (la que tiene el foco) y las dos vistas de la división
    EditorPane* pane() const { return _activePane; }
    EditorPane* mainPane() const { return _mainPane; }
    EditorPane* subPane() const { return _subPane; }
    QSplitter* splitter() const { return _splitter; }
    EditorView* editor() const;
    DocStatusBar* docStatusBar() const { return _statusBar; }
    QuickPicker* statusPicker() const { return _picker; } // para las pruebas
    QuickPicker* ensurePicker(); // la lista con buscador (se crea la primera vez)
    BufferId currentBuffer() const;

    // --- Archivo -------------------------------------------------------------
    BufferId newDocument();
    // doOpen: si ya está abierto lo activa; un directorio abre sus archivos.
    // Con `askToCreate` (línea de comandos) ofrece crear los que no existen.
    BufferId openFile(const QString& path, bool askToCreate = false);
    void openFiles(const QStringList& paths, bool askToCreate = false);
    void openWithDialog();
    bool saveBuffer(BufferId id);
    bool saveBufferAs(BufferId id, bool isCopy = false);
    // Guardar como sin preguntar el nombre (NPPM_SAVECURRENTFILEAS)
    bool saveBufferTo(BufferId id, const QString& absolutePath, bool isCopy = false);
    bool saveAll();
    bool reloadBuffer(BufferId id);
    bool closeBuffer(BufferId id);
    bool closeAll();
    bool closeAllBut(BufferId keep);
    // Archivo › Cerrar varios documentos: todos menos los fijados; los que no tienen cambios
    bool closeAllButPinned();
    bool closeAllUnchanged();
    // Ver › Pestaña: ir a la pestaña N (desde 0) y mover la actual (sin cruzar las fijadas)
    void goToTab(int index);
    void moveCurrentTab(int delta);
    // Ver: siempre visible, pantalla completa (F11), Post-It (F12)
    void toggleAlwaysOnTop();
    void toggleFullScreen();
    void togglePostIt();
    bool isPostIt() const { return _postIt; }
    // Ver › Sincronizar el desplazamiento vertical/horizontal de las dos vistas
    void setScrollSync(bool vertical);
    // Escribe el texto en lugar de la selección, en un solo paso de deshacer
    void insertText(const QString& text);
    // Los documentos abiertos (las dos vistas, sin repetir): sus nombres o sus rutas
    QStringList openDocumentNames(bool paths) const;
    // IDM_EDIT_MULTISELECTALL*/NEXT*: SCFIND_MATCHCASE, SCFIND_WHOLEWORD
    void multiSelect(int searchFlags, bool all);
    // Ver › Resumen: ruta, fechas, caracteres, palabras, líneas, tamaño y selección
    QString documentSummary() const;
    // Ver › Seguimiento (tail -f) del documento actual
    void toggleMonitoring();
    // Ver › Ajuste de línea: el del documento actual, en las vistas que lo muestran (fase 103)
    void setCurrentWordWrap(bool on);
    // Herramientas › … › Generar desde la selección al portapapeles
    bool hashSelectionToClipboard(QCryptographicHash::Algorithm algorithm);
    // Archivo › Renombrar: el archivo en disco (con el diálogo de guardar) o, sin archivo, el
    // nombre de la pestaña (fileRename)
    bool renameBuffer(BufferId id);
    // Archivo › Mover a la papelera (fileDelete): pregunta, lo manda a la papelera y lo cierra
    bool moveBufferToTrash(BufferId id);
    // Archivo › Abrir con la aplicación predeterminada
    bool openInDefaultViewer(BufferId id);
    // La papelera (QFile::moveToTrash; las pruebas ponen otra)
    void setFileTrasher(std::function<bool(const QString&)> trasher) { _trashFile = std::move(trasher); }
    // Editar › Sobre la selección: la ruta seleccionada o la que está junto al cursor
    // (NPPM_GETFILENAMEATCURSOR), ya resuelta (resolveSelectedPath)
    QString selectedPath() const;
    // Abrirla en Edita o abrir su carpeta. false (con aviso) si no existe
    bool openSelectedPath(bool folder);
    // Tapar la selección con █ (o ● con `bullet`, Mayús en N++)
    void redactSelection(bool bullet);
    // Buscar la selección (o la palabra del cursor) en internet; false sin nada que buscar
    bool searchOnInternet();
    // Editar › Formatear documento con la herramienta del lenguaje (core/Formatters). NoTool si
    // no hay ninguna para ese lenguaje (entonces va el servidor de lenguaje)
    enum class FormatOutcome { NoTool, Formatted, Unchanged, Failed };
    FormatOutcome formatWithTool(EditorView& view, BufferId id, bool useSelection, QString* error = nullptr);
    // El corrector ortográfico: revisar ya lo que se ve (sin esperar) y el que usa
    void checkSpellingNow();
    SpellChecker* spellChecker() const { return _spell.get(); }
    // contextMenu.xml del usuario (lo crea con el de serie si no está)
    QString contextMenuPath() const;
    // El menú del clic derecho en el editor, según contextMenu.xml (el que llama lo borra)
    QMenu* buildEditorContextMenu();
    // tabContextMenu.xml del usuario (opcional, como en N++: solo si existe cambia el menú)
    QString tabContextMenuPath() const;
    // El menú del clic derecho en la pestaña de `id`: el de tabContextMenu.xml, o el de serie
    QMenu* buildTabContextMenu(BufferId id);
    // Ver › Abrir o Mover en otra ventana (docOpenInNewInstance): lanza Edita con el documento
    // (guardado y con nombre); al moverlo se cierra aquí, y la ventana si se queda sin nada
    bool openInNewInstance(bool move);
    // Cómo se lanza la otra ventana (con QProcess; las pruebas ponen el suyo)
    void setInstanceLauncher(std::function<bool(const QStringList&)> launcher) { _launchInstance = std::move(launcher); }
    // Configuración › Importar: copia los plugins (.so o paquetes .zip) y los temas; cuántos
    int importPlugins(const QStringList& files);
    int importThemes(const QStringList& files);
    // Configuración › Importar › Importar desde Notepad++: importa, informa de lo hecho y ofrece
    // reiniciar si hace falta (fase 120)
    nppimport::Report importFromNpp(const nppimport::Source& source, const std::set<nppimport::Item>& items);
    // Al arrancar (main.cpp): si hay una configuración de Notepad++ y nunca se ofreció, pregunta
    // una vez si importarla. true si preguntó (fase 121)
    bool offerNppImport(const QString& home, const QStringList& mountRoots = {});
    // Cómo se abre el asistente con lo encontrado (el diálogo; las pruebas ponen el suyo)
    void setNppImportRunner(std::function<void(std::vector<nppimport::Source>)> runner) { _nppImportRunner = std::move(runner); }
    void showNppImport(std::vector<nppimport::Source> found);
    // Buscar › Buscar caracteres en un rango: el siguiente (o el anterior) con código Unicode entre
    // `low` y `high`, seleccionado. false si no hay
    bool findCharInRange(char32_t low, char32_t high, bool forward, bool wrap);
    // Doble clic en un enlace (URL_INDIC): lo abre. false si en esa posición no hay enlace
    bool openLinkAt(sptr_t position);
    // Ctrl + doble clic: selecciona lo que hay entre los delimitadores de Preferencias ›
    // Delimitadores alrededor de la posición. false si no los hay
    bool selectDelimitedAt(sptr_t position);
    // Ayuda › Información de depuración
    QString debugInfo() const;

signals:
    // Terminó una búsqueda de versiones nuevas (_latestRelease tiene el resultado)
    void releaseChecked();

public:
    void showDebugInfo();
    bool closeAllToLeft(BufferId id);
    bool closeAllToRight(BufferId id);

    // --- Imprimir (Notepad_plus::filePrint, Printer) ------------------------------------
    // Archivo > Imprimir…: diálogo de impresión (con selección y páginas)
    void printWithDialog();
    // Archivo > Imprimir ahora: la impresora por defecto, sin diálogo
    void printNow();
    // Archivo > Exportar a PDF…; devuelve las páginas (0 si se canceló o falló)
    int exportToPdf();
    int exportToPdf(const QString& path, bool selectionOnly = false);
    // Imprime el documento actual en cualquier dispositivo paginado
    int printCurrent(QPagedPaintDevice& device, bool selectionOnly = false, int fromPage = 0, int toPage = 0);

    // --- Codificación (menú "Codificación") ------------------------------------
    // "Codificar en UTF-8/UTF-8-BOM/UTF-16…"
    void encodeAs(UniMode mode);
    // "Juegos de caracteres > X": vuelve a leer el archivo con ese codepage
    void reinterpretAs(int codepage);
    // "Convertir a…": cambia cómo se guardará; el texto no cambia
    void convertTo(const TextEncoding& encoding);

    // --- Vista dividida (Notepad_plus::docGotoAnotherEditView…) ------------------------
    void moveToOtherView();
    void cloneToOtherView();
    // F8: pasa el foco a la otra vista, si está en uso
    void switchToOtherView();
    // Divide en horizontal o en vertical
    void toggleSplitOrientation();
    void setActivePane(EditorPane* pane);

    // --- Sesión (session.xml) ------------------------------------------------------------
    QString sessionPath() const;
    // getCurrentOpenedFiles: lo que hay abierto ahora
    // `named`: para Archivo › Guardar sesión: solo archivos que existen (sin copias ni
    // documentos sin título) y, si `withFolders`, las carpetas del explorador
    Session captureSession(bool named = false, bool withFolders = true);
    // Archivo › Cargar sesión (fileLoadSession): añade los archivos y las carpetas de la
    // sesión a lo que ya está abierto. false si no es una sesión
    bool loadSessionFile(const QString& path);
    // Archivo › Guardar sesión (fileSaveSession)
    bool saveSessionFile(const QString& path, bool withFolders);
    // isFileSession: tiene la extensión de las sesiones (Preferencias › Copias de seguridad)
    bool isSessionFile(const QString& path) const;
    // loadSession: abre los archivos de la sesión (los que falten se omiten)
    void restoreSession(const Session& session, QStringList* missing = nullptr);
    // Lee session.xml (o su copia de seguridad si está dañado) y lo restaura
    bool restoreLastSession();
    bool saveSession();
    // -nosession: ni se lee ni se guarda la sesión
    void setSessionEnabled(bool enabled);
    void restoreWindowGeometry();

    // --- Preferencias (config.xml) ----------------------------------------------------
    const Preferences& preferences() const { return _prefs; }
    // Aplica y guarda en config.xml
    void setPreferences(const Preferences& prefs);
    // Configuración > Preferencias…
    // Con `page`, la página de Preferencias que se abre (p. ej. "searchEngine")
    void showPreferences(const QString& page = QString());
    // Configuración > Configurador de estilos…
    void showStyleConfigurator();
    // Configuración > Shortcut Mapper… (ShortcutMapper de N++)
    void showShortcutMapper();
    // Todas las órdenes con sus atajos (menú, macros, plugins y Scintilla)
    std::vector<ShortcutEntry> shortcutEntries() const;
    // Cambia los atajos de una orden, los aplica y los guarda en shortcuts.xml
    bool setShortcutKeys(ShortcutEntry::Kind kind, const QString& id, const std::vector<KeyCombo>& keys);

    // --- Archivos recientes (<History> de config.xml) ------------------------------------
    // El más reciente primero; como N++, se añaden al cerrarlos y salen al abrirlos
    const QStringList& recentFiles() const { return _recentFiles; }
    void clearRecentFiles();
    // Ctrl+Mayús+T: vuelve a abrir el último archivo cerrado
    BufferId reopenLastClosed();

    // --- Seguridad de los datos ------------------------------------------------------------
    // NppGUI::isSnapshotMode: copias periódicas y sesión con cambios sin guardar.
    // Requiere recordar la sesión y no haber arrancado con --nosession.
    bool isSnapshotMode() const;
    // Copia de los documentos con cambios nuevos (cada snapshotBackupTiming ms);
    // si cambia alguna ruta de copia también guarda la sesión
    void backupNow();
    // Notepad_plus::checkModifiedDocument: compara con el disco los documentos
    // vigilados (el visible o todos, según "Auto-detection") y pregunta si recargar
    // los que cambiaron fuera o mantener los que se borraron
    void checkModifiedDocuments();
    QFileSystemWatcher* fileWatcher() const { return _fileWatcher; }

    // --- Lenguaje y estilos ----------------------------------------------------------
    // Menú Lenguaje: fija el lenguaje del documento actual (ya no se redetecta)
    void setLanguage(LangType lang);
    // Lenguaje > Definido por el usuario > nombre
    void setUserLanguage(const QString& name);
    // Lenguaje de un plugin de lexer (IDM_LANG_EXTERNAL + i en N++)
    void setExternalLanguage(const QString& name);
    // NPPM_GETCURRENTLANGTYPE…: L_EXTERNAL + índice para los de un plugin
    int langTypeForPlugins(const Buffer& buffer) const;
    // Lenguaje > Definir tu lenguaje… (UserDefineDialog)
    void showUserLanguageDialog();
    // Importa un userDefineLang de N++; devuelve los lenguajes importados
    QStringList importUserLanguage(const QString& path);
    // Tras cambiar los lenguajes del usuario: redetecta y vuelve a colorear
    void userLanguagesChanged();
    // Vuelve a leer langs.xml y los estilos (Ver > Tema > Recargar)
    void reloadSyntax();
    // Ver > Tema: lo aplica y lo recuerda para el modo actual (claro u oscuro)
    bool setTheme(const QString& path);
    // Modo claro u oscuro (DarkMode de N++): paleta, iconos y el tema de ese modo
    void applyAppearance();
    // La barra de herramientas (los botones de N++, en su orden)
    QToolBar* toolBar() const { return _toolBar; }
    // Paneles de Ver (Lista de documentos, Mapa del documento, Lista de funciones,
    // Explorador de carpetas), como los de N++
    DocumentListPanel* documentListPanel() const { return _docListPanel; }
    DocumentMapPanel* documentMapPanel() const { return _docMapPanel; }
    RegexTesterPanel* regexTesterPanel() const { return _regexTester; }
    TerminalPanel* terminalPanel() const { return _terminal; }
    LspManager* lsp() const { return _lsp.get(); }
    ProblemsPanel* problemsPanel() const { return _problems; }
    // Comparar (no existe en N++ sin el plugin Compare): con la otra vista, con lo guardado
    // o con la versión de Git; la referencia va en la otra vista
    enum class CompareWith { OtherView, Saved, GitHead };
    bool startCompare(CompareWith with);
    // Compara el documento actual con estos bytes (como en el disco), abiertos en la otra vista
    bool compareWithBytes(const QByteArray& bytes, const QString& label);
    // Archivo › Historial local (fase 83)
    LocalHistory& localHistory() const { return *_history; }
    LocalHistoryPanel* localHistoryPanel() const { return _localHistoryPanel; }
    // Ejecutar › Ejecutar una tarea (fase 84): las tareas del proyecto del documento actual
    QString taskRoot() const;
    void pickTask();
    void runTask(const tasks::Task& task);
    void rerunTask();
    TaskRunner* taskRunner() const { return _taskRunner; }
    TaskOutputPanel* taskOutputPanel() const { return _taskOutput; }
    // Git desde el margen (fase 85): descartar o pasar al índice el bloque de la línea `line`
    // (desde 0) del documento actual, y el panel Ver › Git
    bool revertGitHunk(int line);
    bool stageGitHunk(int line);
    QString gitTopLevel() const;
    void refreshGitCommitPanel();
    GitCommitPanel* gitCommitPanel() const { return _gitCommit; }
    void stopCompare();
    CompareSession* compareSession() const { return _compare.get(); }
    GitStatus* gitStatus() const { return _gitStatus; }
    GitBlame* gitBlameOfCurrentView() const;
    // Abre en un documento nuevo el commit de la línea del cursor (git show)
    bool showCommitOfCurrentLine();
    // Fragmentos de código: la lista para elegir uno y el archivo del usuario del lenguaje
    SnippetLibrary* snippetLibrary() const { return _snippets; }
    SnippetController* snippetControllerOfCurrentView() const;
    void showSnippetPicker();
    // LSP: acciones de código (Ctrl+.), símbolos del proyecto y pistas al final de las líneas
    void showCodeActions();
    void showWorkspaceSymbols();
    void scheduleLspDecorations(int index);
    void editUserSnippets();
    // Vuelve a leer el estado de Git de las carpetas de trabajo (en un momento)
    void scheduleGitStatus();
    // Terminal integrada: la abre (con una terminal en `directory`, o en la del documento)
    void openTerminal(const QString& directory = {});
    void toggleTerminal();
    void runSelectionInTerminal();
    // Servidor de lenguaje: lo de F12, Mayús+F12, renombrar y dar formato
    void goToDefinition();
    void findReferences();
    void renameSymbol();
    void formatDocument();
    // Aplica un WorkspaceEdit de LSP (abre los archivos que haga falta). Devuelve los documentos cambiados, o -1
    int applyWorkspaceEdit(const QJsonObject& edit, lsp::PositionEncoding encoding);
    FunctionListPanel* functionListPanel() const { return _functionListPanel; }
    FileBrowserPanel* folderPanel() const { return _folderPanel; }
    QDockWidget* panelDock(const QString& name) const;
    // Archivo > Abrir carpeta como espacio de trabajo: la añade y muestra el panel
    bool addFolderToWorkspace(const QString& folder);
    // Lo que pide otra instancia (o la línea de comandos): abrir archivos, ir a una
    // línea; con `raise`, traer la ventana al frente (NPPM_INTERNAL_RESTOREFROMMINIMIZED)
    void openFromOtherInstance(const InstanceRequest& request, bool raise);
    // Sin el menú de QMainWindow para ocultar barras: eso va en Preferencias
    QMenu* createPopupMenu() override { return nullptr; }

    // --- Buscar (FindReplaceDlg + Notepad_plus::findInFiles…) -----------------------
    FindReplaceDialog* findDialog();
    SearchResultsPanel* resultsPanel() const { return _results; }
    void showFindDialog(FindReplaceDialog::Tab tab);
    // Texto del último mensaje de estado de la búsqueda (el del diálogo)
    QString lastSearchStatus() const { return _lastSearchStatus; }

    FindResult findNextInCurrent(const SearchOptions& options);
    bool replaceInCurrent(const SearchOptions& options);
    int replaceAllInCurrent(const SearchOptions& options);
    int countInCurrent(const SearchOptions& options);
    // Pestaña Marcar (ProcessMarkAll): marca las coincidencias con el estilo «Find Mark Style»
    // y, con `bookmarkLine`, pone un marcador en sus líneas; `purge` borra antes las marcas
    int markAllInCurrent(const SearchOptions& options, bool bookmarkLine, bool purge);
    // FindReplaceDlg::clearMarks: en la selección o en todo el documento
    void clearMarks(bool inSelection, bool bookmarkLine);
    // ScintillaEditView::markedTextToClipboard: el texto con esos estilos, en orden
    void copyStyledText(const std::vector<int>& indicators);
    int findAllInCurrent(const SearchOptions& options);
    int findAllInOpenDocuments(const SearchOptions& options);
    int replaceAllInOpenDocuments(const SearchOptions& options);
    void findInFiles(const QString& directory, const QString& filters, bool recursive, bool includeHidden,
                     const SearchOptions& options);
    void replaceInFiles(const QString& directory, const QString& filters, bool recursive, bool includeHidden,
                        const SearchOptions& options);
    bool isFileSearchRunning() const;
    void cancelFileSearch();
    // Ctrl+F3 / Ctrl+Mayús+F3: busca la selección o la palabra del cursor
    void findSelectedText(bool backward);
    // Vuelve a un resultado del panel (doble clic, F4)
    void openSearchResult(const QString& path, BufferId buffer, SciPos start, SciPos end);

    // --- Autocompletado (Editar > Autocompletado) ------------------------------------
    AutoCompletion* autoCompletion(const EditorPane* pane) const;

    // --- Macros (menú Macro) -----------------------------------------------------------
    bool isRecordingMacro() const { return _recordingMacro; }
    // Ctrl+Mayús+R: empieza o termina la grabación
    void toggleMacroRecording();
    const Macro& currentMacro() const { return _macro; }
    // Notepad_plus::macroPlayback: todos los pasos se deshacen de una vez
    void playMacro(const Macro& macro);
    // WM_MACRODLGRUNMACRO: `times` veces o, si es negativo, hasta el final del archivo
    void runMacro(const Macro& macro, int times);
    // Guarda la macro grabada en shortcuts.xml con un nombre y un atajo
    bool saveCurrentMacro();
    const std::vector<SavedMacro>& savedMacros() const { return _savedMacros; }
    bool deleteSavedMacro(int index);
    // Menú Ejecutar (RunDlg, UserCommand de N++)
    void showRunDialog();
    // La orden con sus $(VARIABLES) sustituidas para el documento y el cursor actuales
    QString expandRunCommand(const QString& command) const;
    // Command::run: una dirección se abre en el navegador; lo demás, con /bin/sh -c en la
    // carpeta del documento. false si no se pudo lanzar
    bool runCommand(const QString& command);
    // Guarda la orden en el menú Ejecutar (pide el nombre y el atajo)
    bool saveUserCommand(const QString& command);
    bool deleteUserCommand(int index);
    const std::vector<UserCommand>& userCommands() const { return _userCommands; }
    RunDialog* runDialog() const { return _runDialog; }
    // Menú Ventana (WindowsMenu, WindowsDlg de N++)
    enum class TabSort { Name, Path, Type, Size, Modified };
    // Ventana › Ordenar por: las pestañas de la vista actual
    void sortTabs(TabSort by, bool ascending);
    void showWindowsDialog();
    WindowsDialog* windowsDialog() const { return _windowsDialog; }
    QString shortcutsPath() const;

    // --- Plugins (menú Plugins) ----------------------------------------------------------
    PluginManager* plugins() const { return _plugins.get(); }
    // Plugins que no se pudieron cargar, con el motivo
    const QStringList& pluginWarnings() const { return _pluginWarnings; }
    // Carpetas donde se buscan: $EDITA_PLUGIN_PATH, ~/.config/edita/plugins y las de la aplicación
    QStringList pluginDirectories() const;
    // Plugins > Administrador de plugins (PluginsAdminDlg): lo que necesita el diálogo
    PluginsAdminContext pluginsAdminContext() const;
    void showPluginsAdmin();
    // Cerrar y volver a abrir Edita (tras instalar o quitar plugins, como N++)
    bool restartApplication();
    // NPPN_READY: al terminar de arrancar (tras restaurar la sesión)
    void notifyPluginsReady();
    // Lo que contesta la ventana a los mensajes NPPM_* de los plugins
    intptr_t handlePluginMessage(unsigned int message, uintptr_t wParam, intptr_t lParam);

    // --- Edición -----------------------------------------------------------------
    // IDM_EDIT_TRIMTRAILING: quita los espacios y tabulaciones del final de las líneas
    // (las seleccionadas o todas)
    void trimTrailingSpaces();
    // IDM_EDIT_SORTLINES_*: si una línea impide el orden numérico, lo dice (SortingError)
    void sortCurrentLines(SortKind kind, bool descending);
    // Editar > Comentar (IDM_EDIT_BLOCK_COMMENT, _SET, BLOCK_UNCOMMENT, STREAM_COMMENT, STREAM_UNCOMMENT)
    enum class CommentKind { Toggle, Comment, Uncomment, Stream, StreamUncomment };
    void commentCurrent(CommentKind kind);
    // Símbolos de comentario del lenguaje del documento (langs.xml o el lenguaje del usuario)
    CommentSymbols commentSymbols(BufferId id) const;
    void convertEol(EolType eol);
    // Línea y columna empezando en 1 (opciones -n y -c de la línea de comandos)
    void goToLine(int line, int column = 1);
    // Paleta de órdenes (">"), «Ir a archivo» ("") e «Ir a símbolo» ("@"); no existen en N++
    void showCommandPalette(const QString& prefix);
    CommandPalette* commandPalette() const { return _palette; }
    // Para las pruebas
    GitChanges* gitChangesOfCurrentView() const;
    ScrollBarMarks* scrollBarMarksOfCurrentView() const;
    ColorPreview* colorPreviewOfCurrentView() const;
    RainbowBrackets* rainbowBracketsOfCurrentView() const;
    Breadcrumbs* breadcrumbsOfCurrentView() const;
    StickyScroll* stickyScrollOfCurrentView() const;
    FindBar* findBarOfCurrentView() const;
    NotificationBar* notificationBar() const { return _notifications; }
    // Página de inicio (no existe en N++): se ve mientras el único documento es uno nuevo
    // y vacío, o al pedirla en Ayuda
    WelcomePage* welcomePage() const { return _welcome; }
    bool isWelcomeVisible() const;
    void showWelcomePage();
    // El manual de usuario en ese capítulo y apartado ("03-editing.md", "multiple-selection")
    void showManual(const QString& chapter = {}, const QString& anchor = {});
    // F1 (fase 95): la sección del manual del diálogo o panel de ese widget (context_help), o el
    // manual si no tiene una
    void showContextHelp(QWidget* widget);
    // La sección del manual que explica una orden (Manual::placeOf)
    void showManualFor(const QString& command);
    ManualWindow* manualWindow() const { return _manual; }
    // Menú y atajo de cada orden con nombre ("actionFind"), para el manual
    Manual::Commands manualCommands() const;
    const QStringList& recentFolders() const { return _recentFolders; }

protected:
    void closeEvent(QCloseEvent* event) override;
    void changeEvent(QEvent* event) override;

    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;

private:
    void createMenus();
    void createToolBar();
    void createPanels();
    void updatePanels();
    void showRegexTester();
    void fillRegexSample();
    QString terminalDirectory() const;
    void attachToLsp(BufferId id);
    void updateDiagnostics();
    void updateSnippetContext(EditorPane* pane);
    void updateLspDecorations(int index);
    void updateProblemsField();
    void goToLspPosition(const QString& path, int line, int character);
    void goToLocation(const QString& path, int line, int character, lsp::PositionEncoding encoding);
    BufferId openReference(EditorPane* pane, const QString& name, const std::string& utf8, const Buffer& like);
    bool beginCompare(EditorPane* oldPane, EditorPane* newPane, BufferId temp);
    void refreshLocalHistory();
    void recordLocalHistory(const QString& path, bool beforeSaving);
    void connectLocalHistory();
    void connectTasks();
    void connectGitCommit();
    // El historial del panel Git (fase 98): los commits y el diff de uno en un documento
    void refreshGitHistory();
    void stopGitHistory();
    void openCommitDiff(const QString& hash, const QStringList& paths);
    QString _gitHistoryTop; // el repositorio del historial que se ve
    QProcess* _gitHistoryProcess = nullptr; // git log del panel (sin esperar)
    QProcess* _gitCommitProcess = nullptr; // el commit en curso (sin esperar: los hooks tardan)
    void showGitHunkMenu(int line, const QPoint& globalPos);
    void reloadGitDecorations();
    void compareChanged();
    void applyTerminalStyle();
    // Recuerda los atajos de serie y aplica los de shortcuts.xml (tras crear menús y plugins)
    void applyShortcuts();
    void applyScintillaKeys(int sciCommand, const std::vector<KeyCombo>& before, const std::vector<KeyCombo>& after);
    // El tema (ruta, "" = el de serie) que corresponde a un nombre de DarkMode
    QString themePathFor(const QString& name, bool dark) const;
    QMenu* createEncodingMenu();
    QMenu* createEolMenu();
    QMenu* createLanguageMenu();
    // Sus lenguajes, agrupados por inicial o no (langMenuCompact) y sin los ocultos
    void populateLanguageMenu();
    void formatBeforeSave(BufferId id); // Preferencias › Formato › Al guardar
    void loadSpellDictionaries();
    void refreshBeginEndSelect(bool column);
    void scheduleSpelling(EditorPane* pane);
    void checkSpelling(EditorPane* pane);
    void addExternalLanguageActions(); // los de los plugins de lexer, antes de «Lenguaje de usuario»
    // Lo que depende del documento de la vista: caracteres de palabra, paréntesis y enlaces
    // (con las limitaciones de los archivos grandes)
    void applyDocumentOptions(EditorPane* pane);
    void refreshUrls(EditorPane* pane);
    bool isLargeFileIn(const EditorPane* pane) const;
    void populateThemeMenu(QMenu* menu);
    void populateUserLanguageMenu();
    // Tras cargar los plugins: sus lexers, en el menú Lenguaje (antes del de usuario)
    void registerExternalLexers();
    // Filtros del diálogo de archivos por lenguaje (setFileOpenSaveDlgFilters)
    QString fileFilters() const;
    QString fileFilterFor(LangType lang) const;
    void afterSave(const QString& path);
    void createSearchMenu();
    void setSearchStatus(const QString& text, FindReplaceDialog::StatusKind kind);
    void selectFoundRange(SciPos start, SciPos end);
    QString scopeText(const SearchOptions& options, bool isEntire) const;
    QString textForFindField() const;
    // Ejecuta `work` con la vista auxiliar mostrando el documento del buffer
    void withSearchView(const Buffer& buffer, const std::function<void(ScintillaEditBase&)>& work);
    void startFileJob(const FileSearchRequest& request, int alreadyReplaced, int alreadyFiles);
    void showWarnings(const QString& title, const QStringList& warnings);
    void showTabContextMenu(BufferId id, const QPoint& globalPos);
    // Pone en `menu` las órdenes de un contextMenu.xml o tabContextMenu.xml (las que hay)
    void fillMenuFromXml(QMenu* menu, const std::vector<ContextMenuItem>& items);
    // Editar › Pegado especial: el código HTML o RTF del portapapeles, y el contenido binario
    // (con los NUL)
    void pasteClipboardMarkup(bool html);
    void copyBinary(bool cut);
    void pasteBinary();
    // Abrir o Mover en otra ventana: solo con un documento guardado y con nombre
    void refreshTransferActions();

    // Pone un documento en una vista (loadBufferIntoView): si la única pestaña
    // es un "nuevo" sin cambios, ocupa su lugar
    void showLoadedBuffer(BufferId id, EditorPane* pane = nullptr);
    // Quita el documento de las dos vistas y lo libera, sin preguntar
    void discardBuffer(BufferId id, bool keepBackup = false);
    // Quita el documento de una vista; lo libera si la otra no lo muestra
    void removeFromPane(BufferId id, EditorPane* pane);
    // Libera el documento (y lo pasa a "recientes")
    void releaseDocument(BufferId id, bool keepBackup);
    // Pregunta si guardar un documento modificado. false = cancelar
    bool maybeSave(BufferId id, bool offerAll, bool& saveRest, bool& discardRest);
    // `onlyPane`: cerrar solo en esa vista (los clones de la otra siguen abiertos)
    bool closeBuffers(const std::vector<BufferId>& ids, bool exiting, EditorPane* onlyPane = nullptr);
    void connectPane(EditorPane* pane);
    EditorPane* otherPane(const EditorPane* pane) const;
    EditorPane* paneContaining(BufferId id) const;
    // Documentos de las dos vistas, sin repetir (primero la principal)
    std::vector<BufferId> allBuffers() const;
    // showView/hideView: una vista sin pestañas se oculta (si la otra tiene)
    void updatePaneVisibility();
    void transferToOtherView(bool clone);
    void saveWindowState();
    // Avisa si el texto no cabe en la codificación del documento. false = cancelar
    bool confirmEncodable(BufferId id);
    // Antes de reinterpretar: guardar cambios y aceptar perder el deshacer
    bool prepareReinterpret(BufferId id);
    QString suggestedDirectory() const;
    // Copia de la versión anterior antes de guardar (Backup "action"). false = cancelar
    bool backupBeforeSave(const QString& path);
    // Vuelve a leer un archivo que cambió fuera conservando el cursor de cada vista
    bool reloadFromDisk(BufferId id);
    void handleFileState(BufferId id, DocumentManager::FileState state);
    // Documentos que se comprueban con la detección "solo el documento actual"
    std::vector<BufferId> visibleBuffers() const;
    void syncWatchedFiles();
    void scheduleFileCheck();
    void updateBackupTimer();
    // Aplica _prefs a las vistas, los estilos, los documentos nuevos y los menús
    void applyPreferences();
    void addRecentFile(const QString& path);
    void removeRecentFile(const QString& path);
    void rebuildRecentFilesMenu();
    QString recentFileLabel(const QString& path) const;
    void toggleViewOption(bool Preferences::* option, bool on);
    // Ejecuta una orden de menú grabable en macros (IDM_* de N++)
    void runMenuCommand(int idm, const std::function<void()>& command);
    QAction* actionForCommand(int idm) const;
    void createMacroMenu();
    void createRunMenu();
    void createWindowMenu();
    void rebuildWindowMenu();
    std::vector<WindowsDialog::Row> windowRows() const;
    void rebuildRunMenu();
    void loadPlugins();
    void notifyPlugins(unsigned int code, BufferId id);
    void rebuildMacroMenu();
    void refreshMacroActions();
    void showRunMacroDialog();
    void playMacroSteps(const Macro& macro, std::vector<SciDocument>& undoDocs);
    void endMacroUndo(const std::vector<SciDocument>& undoDocs);
    void copyOrCut(bool cut);

    void updateFindDialogHighlight();
    void refreshCurrentDocument();
    void refreshWindowTitle();
    void refreshMenuChecks();

    DocumentManager _documents;
    SyntaxManager _syntax;
    std::unique_ptr<Prompter> _prompter;
    std::function<bool(const QUrl&)> _openUrl = [](const QUrl& url) { return QDesktopServices::openUrl(url); };
    std::function<bool(const QString&)> _trashFile = [](const QString& path) { return QFile::moveToTrash(path); };
    std::function<void(std::vector<nppimport::Source>)> _nppImportRunner;
    std::function<bool(const QStringList&)> _launchInstance;
    std::unique_ptr<SpellChecker> _spell;
    QStringList _spellCodes;                         // los diccionarios cargados
    QTimer* _spellTimer[2] = {};
    std::map<QString, std::array<bool, 256>> _spellStyles; // los estilos que se revisan, por lenguaje
    class FindCharsDialog* _findCharsDialog = nullptr;
    bool _discardOnClose = false; // cerrar sin preguntar por los cambios (al mandarlo a la papelera)
    QSplitter* _splitter = nullptr;
    EditorPane* _mainPane = nullptr;
    EditorPane* _subPane = nullptr;
    EditorPane* _activePane = nullptr;
    bool _sessionEnabled = true;
    Preferences _prefs;
    QFileSystemWatcher* _fileWatcher = nullptr;
    QTimer* _backupTimer = nullptr;
    bool _checkingFiles = false;
    bool _fileCheckPending = false;
    bool _lockRecentFiles = false;
    DocStatusBar* _statusBar = nullptr;
    QString _lastDirectory;

    FindReplaceDialog* _findDialog = nullptr;
    SearchResultsPanel* _results = nullptr;
    std::unique_ptr<ScintillaEditBase> _searchView; // _invisibleEditView de N++
    SciDocument _searchViewDefaultDoc = 0;
    SearchOptions _lastOptions;
    std::unique_ptr<FileSearchJob> _fileJob;
    QString _lastSearchStatus;

    QActionGroup* _encodingGroup = nullptr;
    std::map<int, QAction*> _codepageActions;     // codepage → acción
    std::map<int, QAction*> _unicodeModeActions;  // UniMode → acción
    QActionGroup* _eolGroup = nullptr;
    std::map<int, QAction*> _eolActions;          // EolType → acción
    QActionGroup* _languageGroup = nullptr;
    // La barra de estado interactiva: las listas con buscador y la sangría elegida ahí
    // para cada documento (se mantiene al cambiar de documento y de tema)
    QMenu* _languageMenu = nullptr;
    QMenu* _encodingMenu = nullptr;
    QMenu* _eolMenu = nullptr;
    QuickPicker* _picker = nullptr;
    struct IndentOverride
    {
        bool useTabs = false;
        int width = 4;
    };
    std::map<BufferId, IndentOverride> _indentOverrides;
    void showStatusPicker(int field);
    void applyIndentOverride(EditorPane* pane);
    void setDocumentIndentation(bool useTabs, int width);
    std::map<int, QAction*> _languageActions;     // LangType → acción
    QMenu* _userLanguageMenu = nullptr;
    std::map<QString, QAction*> _externalLanguageActions; // lenguajes de los plugins de lexer
    QAction* _readOnlyAction = nullptr;
    QAction* _wrapAction = nullptr;
    std::vector<std::pair<bool Preferences::*, QAction*>> _viewOptionActions; // Ver > Mostrar símbolo
    QAction* _showAllAction = nullptr;
    QMenu* _fileMenu = nullptr;
    QAction* _recentAnchor = nullptr;       // separador delante de "Salir"
    std::vector<QAction*> _recentEntries;  // lo que hay que quitar al reconstruir
    QStringList _recentFiles;

    std::unique_ptr<PluginManager> _plugins;
    QStringList _pluginWarnings;
    QMenu* _pluginsMenu = nullptr;
    QToolBar* _toolBar = nullptr;
    std::unique_ptr<FunctionParsers> _functionParsers;
    CommandPalette* _palette = nullptr;
    // Cambios de Git en el margen y marcas en la barra de desplazamiento, de cada vista
    QPointer<GitChanges> _git[2];
    bool _wasMaximized = false;
    bool _postIt = false;
    struct { bool menu = true, toolBar = true, statusBar = true, mainTabs = true, subTabs = true; } _postItState;
    bool _syncScrollV = false;
    bool _syncScrollH = false;
    bool _syncingScroll = false;
    sptr_t _syncLineOffset = 0;
    int _multiSelectFlags = 0;
    QTimer* _monitorTimer = nullptr;
    void checkMonitoredDocuments();
    sptr_t _syncXOffset = 0;
    void syncScroll(EditorView* source);
    QNetworkAccessManager* _updateNetwork = nullptr;
    QPointer<QNetworkReply> _updateReply;
    void updateCheckFinished(QNetworkReply* reply, bool manual);
    // La última búsqueda de versiones de esta sesión, para Acerca de; las que lanza Acerca de
    // no muestran avisos (_updateQuiet)
    struct LatestRelease
    {
        bool known = false;
        QString version; // vacío: no hay una más nueva para este canal
        QUrl page;
        QString error;
    } _latestRelease;
    bool _updateQuiet = false;
    QPointer<GitBlame> _blame[2];
    SnippetLibrary* _snippets = nullptr;
    QPointer<SnippetController> _snippetControllers[2];
    QTimer* _lspDecorationTimer[2] = {nullptr, nullptr};
    int _lightbulbLine[2] = {-1, -1};
    QMetaObject::Connection _symbolQuery;
    QPointer<QTimer> _workspaceSymbolTimer;
    QPointer<ScrollBarMarks> _scrollMarks[2];
    QPointer<ColorPreview> _colorPreview[2];
    QPointer<RainbowBrackets> _rainbow[2];
    // CSV (fase 99): los colores por columna de cada vista y las órdenes de Editar › CSV
    QPointer<CsvColumns> _csv[2];
    void updateCsvColumns();
    // JSON y YAML (fase 100): Editar › JSON/YAML
    bool currentIsYaml() const;
    std::optional<data::Node> parseStructuredData(bool yaml, bool reportErrors);
    void validateStructuredData();
    void copyStructuredDataPath();
    void reformatJson(bool pretty);
    void convertStructuredData(bool toYaml);
    void transformCsv(const std::function<QString(const QString&, QChar, int)>& transform);
    QPointer<Breadcrumbs> _breadcrumbs[2];
    QPointer<StickyScroll> _sticky[2];
    QPointer<FindBar> _findBar[2];
    bool _findBarUsedLast = false; // F3 sigue a la barra (si no, al diálogo)
    void showFindBar(bool replace);
    QTimer* _symbolTimer[2] = {};
    void updateBreadcrumbs(int index, bool symbols);
    // Lo que encuentra el analizador de funciones en cada documento, para la ruta de
    // navegación: analizar un archivo grande tarda (la Lista de funciones de N++ busca con
    // expresiones regulares), así que no se repite al volver a su pestaña. Vale mientras no
    // cambien el lenguaje ni el texto (la longitud y el historial de deshacer, que cambian
    // también si lo edita otra orden)
    struct SymbolCacheEntry
    {
        int language = -1;
        QString userLanguage;
        sptr_t length = -1;
        sptr_t undoActions = -1;
        sptr_t undoCurrent = -1;
        bool parsed = false;
        std::vector<FunctionInfo> found;
    };
    mutable std::map<BufferId, SymbolCacheEntry> _symbolCache;
    // Las funciones del documento (de la caché, o analizándolo); nullptr si no hay analizador
    const SymbolCacheEntry* functionsOf(BufferId id, const EditorView* view) const;
    // Lenguaje del documento de la vista: vista previa de colores y paréntesis por colores
    void updateLanguageDecorations(int index);
    NotificationBar* _notifications = nullptr;
    QStackedWidget* _centerStack = nullptr;
    WelcomePage* _welcome = nullptr;
    ManualWindow* _manual = nullptr;
    BufferId _welcomeDismissed = kInvalidBuffer; // el documento nuevo en el que ya se empezó
    bool _welcomeForced = false;                 // pedida en Ayuda
    bool _welcomeUpdatePending = false;
    QStringList _recentFolders;                  // carpetas abiertas como espacio de trabajo
    void createWelcomePage();
    void scheduleWelcomeUpdate();
    void updateWelcome();
    void fillWelcomePage();
    void hideWelcome(bool focusEditor);
    GitChanges* gitChanges(const EditorPane* pane) const;
    void updateGitDocument(EditorPane* pane);
    void goToGitChange(bool forward);
    QThread* _paletteScan = nullptr;
    std::shared_ptr<std::atomic_bool> _paletteScanCancel;
    // Ver › TODO (fase 96): el documento actual al momento; las carpetas de trabajo, en otro hilo
    TodoPanel* _todoPanel = nullptr;
    QTimer* _todoTimer = nullptr;
    QThread* _todoScan = nullptr;
    std::shared_ptr<std::atomic_bool> _todoScanCancel;
    void scheduleTodo();
    void refreshTodo();
    void stopTodoScan();
    void openTodo(const QString& path, int line, int column);
    // Las carpetas de Carpeta como espacio de trabajo o, sin ellas, la del documento
    QStringList workspaceRoots() const;
    QSet<QString> _paletteFiles; // las rutas que ya están en «Ir a archivo»
    void fillPalette(CommandPalette::Mode mode);
    std::vector<CommandPalette::Item> paletteCommands() const;
    std::vector<CommandPalette::Item> paletteSymbols() const;
    void startPaletteFileScan();
    void stopPaletteFileScan();
    DocumentListPanel* _docListPanel = nullptr;
    DocumentMapPanel* _docMapPanel = nullptr;
    FunctionListPanel* _functionListPanel = nullptr;
    FileBrowserPanel* _folderPanel = nullptr;
    RegexTesterPanel* _regexTester = nullptr;
    TerminalPanel* _terminal = nullptr;
    CharacterPanel* _charPanel = nullptr;
    ClipboardHistoryPanel* _clipboardPanel = nullptr;
    std::unique_ptr<LspManager> _lsp;
    ProblemsPanel* _problems = nullptr;
    LocalHistoryPanel* _localHistoryPanel = nullptr;
    TaskOutputPanel* _taskOutput = nullptr;
    GitCommitPanel* _gitCommit = nullptr;
    bool _gitCommitRefreshPending = false;
    TaskRunner* _taskRunner = nullptr;
    std::optional<tasks::Task> _lastTask;
    QMap<QString, std::vector<LspManager::Diagnostic>> _taskDiagnostics; // los errores de la última tarea
    int _taskErrors = 0;
    int _taskWarnings = 0;
    bool _taskDiagnosticsPending = false;
    std::unique_ptr<LocalHistory> _history;
    std::unique_ptr<CompareSession> _compare;
    GitStatus* _gitStatus = nullptr;
    QTimer* _gitStatusTimer = nullptr;
    BufferId _compareBuffers[2] = {kInvalidBuffer, kInvalidBuffer}; // referencia, documento
    BufferId _compareTemp = kInvalidBuffer;                          // la referencia que se creó
    bool _compareIgnoreSpaces = false;
    bool _compareIgnoreCase = false;
    std::vector<QPointer<QDockWidget>> _panelDocks; // al cerrar se destruyen antes que la ventana
    ShortcutsConfig _shortcutConfig;
    // Paneles de los plugins (NPPM_DMMREGASDCKDLG): se destruyen antes de descargar los plugins
    struct PluginDock
    {
        QDockWidget* dock = nullptr;
        QWidget* client = nullptr;
        QString module;
        QString name;
    };
    std::vector<PluginDock> _pluginDocks;
    PluginDock* pluginDock(const QWidget* client);
    intptr_t registerPluginDock(const EditaDockData& dockData);
    // Recursos que reparte NPPM_ALLOCATE* (rangos de N++: ID_PLUGINS_CMD_DYNAMIC, MARKER_PLUGINS, INDICATOR_PLUGINS)
    int _nextDynamicCommand = 23000;
    int _nextMarker = 1;
    int _nextIndicator = 9;

    std::unique_ptr<AutoCompletion> _mainAuto;
    std::unique_ptr<AutoCompletion> _subAuto;

    bool _recordingMacro = false;
    bool _playingMacro = false;
    bool _lastStepWasCr = false;
    int _suppressRecording = 0; // > 0: lo que llega de Scintilla no se graba
    Macro _macro;
    std::vector<SavedMacro> _savedMacros;
    std::vector<UserCommand> _userCommands;
    QMenu* _runMenu = nullptr;
    QAction* _runCommandsEnd = nullptr; // separador antes de «Modificar atajo/Eliminar orden…»
    std::vector<QAction*> _userCommandActions;
    QStringList _runHistory;
    RunDialog* _runDialog = nullptr;
    QMenu* _windowMenu = nullptr;
    QAction* _windowDocumentsStart = nullptr; // separador antes de la lista de documentos
    std::vector<QAction*> _windowDocumentActions;
    WindowsDialog* _windowsDialog = nullptr;
    QMenu* _macroMenu = nullptr;
    QAction* _recordAction = nullptr;
    QAction* _playAction = nullptr;
    QAction* _saveMacroAction = nullptr;
    QAction* _runMacroAction = nullptr;
    QAction* _savedMacrosAnchor = nullptr;
    std::vector<QAction*> _savedMacroActions;
};

} // namespace edita
