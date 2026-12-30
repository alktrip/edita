# Flags de warnings del código propio (no se aplican a third_party/)
add_library(edita_warnings INTERFACE)
target_compile_options(edita_warnings INTERFACE
    -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion
    -Wnon-virtual-dtor -Woverloaded-virtual
    $<$<BOOL:${EDITA_WERROR}>:-Werror>)

include(GNUInstallDirs) # CMAKE_INSTALL_LIBDIR, también en AppInfo.h
configure_file(config/AppInfo.h.in ${CMAKE_CURRENT_BINARY_DIR}/generated/AppInfo.h @ONLY)

# Las versiones de third_party/ para Ayuda › Acerca de (fase 91), de sus propios archivos
set(TP ${PROJECT_SOURCE_DIR}/third_party)
function(_edita_digits_version file var)
    file(READ ${file} raw) # «569» → 5.6.9
    string(STRIP "${raw}" raw)
    string(REGEX REPLACE "^([0-9])([0-9])([0-9]+)$" "\\1.\\2.\\3" v "${raw}")
    set(${var} ${v} PARENT_SCOPE)
endfunction()
_edita_digits_version(${TP}/scintilla/version.txt EDITA_SCINTILLA_VERSION)
_edita_digits_version(${TP}/lexilla/version.txt EDITA_LEXILLA_VERSION)
file(STRINGS ${TP}/pugixml/pugixml.hpp line REGEX "define PUGIXML_VERSION [0-9]+")
string(REGEX REPLACE ".*PUGIXML_VERSION ([0-9]+).*" "\\1" pugi "${line}") # 1160 → 1.16 (mayor·1000 + menor·10)
math(EXPR pugi_major "${pugi} / 1000")
math(EXPR pugi_minor "(${pugi} % 1000) / 10")
set(EDITA_PUGIXML_VERSION "${pugi_major}.${pugi_minor}")
file(STRINGS ${TP}/boostregex/boost/version.hpp line REGEX "define BOOST_LIB_VERSION")
string(REGEX REPLACE ".*\"([0-9]+)_([0-9]+).*" "\\1.\\2" EDITA_BOOST_VERSION "${line}")
file(STRINGS ${TP}/libvterm/include/vterm.h lines REGEX "define VTERM_VERSION_(MAJOR|MINOR)")
string(REGEX REPLACE ".*MAJOR ([0-9]+).*MINOR ([0-9]+).*" "\\1.\\2" EDITA_VTERM_VERSION "${lines}")
set(EDITA_MD4C_VERSION 0.5.2) # third_party/CMakeLists.txt: release-0.5.2
file(STRINGS ${TP}/UPSTREAM.txt line REGEX "^notepad-plus-plus ")
string(REGEX REPLACE "^notepad-plus-plus ([0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f]).*" "\\1" EDITA_NPP_COMMIT "${line}")
configure_file(config/ThirdPartyVersions.h.in ${CMAKE_CURRENT_BINARY_DIR}/generated/ThirdPartyVersions.h @ONLY)
# El commit y su fecha, en cada compilación (cmake/BuildInfo.cmake)
add_custom_target(edita_build_info
    COMMAND ${CMAKE_COMMAND} -DSOURCE_DIR=${PROJECT_SOURCE_DIR} -DOUTPUT=${CMAKE_CURRENT_BINARY_DIR}/generated/BuildInfo.h
            -P ${PROJECT_SOURCE_DIR}/cmake/BuildInfo.cmake
    BYPRODUCTS ${CMAKE_CURRENT_BINARY_DIR}/generated/BuildInfo.h
    COMMENT "Commit de la compilación")

# Núcleo sin widgets (documentos, encoding, configuración…): testeable por separado
add_library(edita_core STATIC
    core/AboutInfo.cpp
    core/CsvTable.cpp
    core/CsvTable.h
    core/StructuredData.cpp
    core/StructuredData.h
    core/TodoScan.cpp
    core/TodoScan.h
    core/AboutInfo.h
    core/ApiFile.cpp
    core/ApiFile.h
    core/Backup.cpp
    core/Backup.h
    core/Codec.cpp
    core/Codec.h
    core/ColumnEditor.cpp
    core/ColumnEditor.h
    core/ConfigXml.cpp
    core/ConfigXml.h
    core/Encoding.cpp
    core/Encoding.h
    core/EncodingDetection.cpp
    core/EncodingDetection.h
    core/Eol.cpp
    core/Eol.h
    core/LangType.cpp
    core/LangType.h
    core/LineOperations.cpp
    core/LineOperations.h
    core/Locale.cpp
    core/Locale.h
    core/FileScan.cpp
    core/LineDiff.cpp
    core/LocalHistory.cpp
    core/LocalHistory.h
    core/Tasks.cpp
    core/Tasks.h
    core/GitHunks.cpp
    core/GitHunks.h
    core/FuzzyMatch.cpp
    core/Macro.cpp
    core/CrashReport.cpp
    core/CrashReport.h
    core/DateTimeFormat.cpp
    core/DateTimeFormat.h
    core/CommandLine.cpp
    core/CommandLine.h
    core/ContextMenuXml.cpp
    core/FileAssociation.cpp
    core/FileAssociation.h
    core/Formatters.cpp
    core/SpellChecker.cpp
    core/SpellChecker.h
    core/Formatters.h
    core/ContextMenuXml.h
    core/NppCommandNames.inc
    core/OnSelection.cpp
    core/OnSelection.h
    core/IssueReport.cpp
    core/IssueReport.h
    core/Minisign.cpp
    core/UpdateCheck.cpp
    core/UpdateCheck.h
    core/Minisign.h
    core/RemoteCatalog.cpp
    core/RemoteCatalog.h
    core/UserCommands.cpp
    core/Macro.h
    core/Paths.cpp
    core/Sandbox.cpp
    core/Paths.h
    core/PluginCatalog.cpp
    core/PluginCatalog.h
    core/PluginInstaller.cpp
    core/PluginInstaller.h
    core/PluginRecipe.cpp
    core/PluginRecipe.h
    core/Preferences.cpp
    core/Preferences.h
    core/Position.h
    core/Session.cpp
    core/Snippet.cpp
    core/Snippet.h
    core/Session.h
    core/TextFile.cpp
    core/TextFile.h)
target_include_directories(edita_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_BINARY_DIR}/generated)
# iconv: en glibc va dentro de libc; en macOS es libiconv
find_package(Iconv REQUIRED)
# OpenSSL (libcrypto): Ed25519 y BLAKE2b para comprobar la firma del catálogo de plugins
find_package(OpenSSL 1.1.1 REQUIRED COMPONENTS Crypto)
target_link_libraries(edita_core
    PUBLIC  Qt6::Core Iconv::Iconv
    PRIVATE uchardet_npp pugixml edita_warnings OpenSSL::Crypto)
add_dependencies(edita_core edita_build_info)
# Builds de desarrollo: los datos se buscan también en el árbol de fuentes. Un paquete no
# debe llevar esa ruta (makepkg avisa: «referencias a $srcdir»)
if(EDITA_SOURCE_DATA)
    target_compile_definitions(edita_core PRIVATE EDITA_SOURCE_DATA_DIR="${PROJECT_SOURCE_DIR}/data")
endif()
# Corrector ortográfico (Hunspell, opcional; se busca en el CMakeLists principal)
if(HUNSPELL_FOUND)
    target_link_libraries(edita_core PRIVATE PkgConfig::HUNSPELL)
    target_compile_definitions(edita_core PRIVATE EDITA_HUNSPELL)
endif()
# Paquetes .zip del administrador de plugins (libzip, opcional; se busca en el CMakeLists principal)
if(LIBZIP_FOUND)
    target_link_libraries(edita_core PRIVATE PkgConfig::LIBZIP)
    target_compile_definitions(edita_core PRIVATE EDITA_HAVE_LIBZIP)
else()
    message(STATUS "libzip no encontrado: el administrador de plugins no podrá instalar paquetes")
endif()

# Documentos abiertos sobre Scintilla (FileManager/Buffer de N++)
add_library(edita_doc STATIC
    doc/Buffer.cpp
    doc/Buffer.h
    doc/DocumentManager.cpp
    doc/DocumentManager.h)
target_link_libraries(edita_doc
    PUBLIC  edita_core scintilla_qt
    PRIVATE edita_warnings)
set_target_properties(edita_doc PROPERTIES AUTOMOC ON)
set_target_properties(edita_core PROPERTIES AUTOMOC ON)

# Sintaxis: langs.xml, stylers.xml/temas y su aplicación a Scintilla
add_library(edita_syntax STATIC
    syntax/DesktopFonts.cpp
    syntax/DesktopFonts.h
    syntax/ExternalLexers.cpp
    syntax/ExternalLexers.h
    syntax/LanguageDetection.cpp
    syntax/LanguageDetection.h
    syntax/LanguageRegistry.cpp
    syntax/LanguageRegistry.h
    syntax/StyleSheet.cpp
    syntax/StyleSheet.h
    syntax/StyleXml.h
    syntax/UserLanguages.cpp
    syntax/UserLanguages.h
    syntax/SyntaxManager.cpp
    syntax/SyntaxManager.h
    syntax/SyntaxStyler.cpp
    syntax/SyntaxStyler.h)
target_link_libraries(edita_syntax
    PUBLIC  edita_core scintilla_qt lexilla Qt6::Gui
    PRIVATE pugixml edita_warnings)
set_target_properties(edita_syntax PROPERTIES AUTOMOC ON)

# Buscar y reemplazar (FindReplaceDlg de N++ sin la interfaz) y buscar en archivos
add_library(edita_search STATIC
    search/FileSearch.cpp
    search/FileSearch.h
    search/SearchEngine.cpp
    search/SearchEngine.h
    search/SearchOptions.cpp
    search/SearchOptions.h
    search/SearchTarget.cpp
    search/SearchTarget.h)
target_link_libraries(edita_search
    PUBLIC  edita_core scintilla_qt
    PRIVATE edita_warnings)
# SCI_OWNREGEX: declara g_exceptionMessage en BoostRegexSearch.h
target_compile_definitions(edita_search PRIVATE SCI_OWNREGEX)
set_target_properties(edita_search PROPERTIES AUTOMOC ON)

# Cliente del Language Server Protocol (sin widgets: testeable por separado)
add_library(edita_lsp STATIC
    lsp/JsonRpc.cpp
    lsp/JsonRpc.h
    lsp/LspClient.cpp
    lsp/LspClient.h
    lsp/LspServers.cpp
    lsp/LspServers.h)
target_link_libraries(edita_lsp
    PUBLIC  edita_core
    PRIVATE edita_warnings)
set_target_properties(edita_lsp PROPERTIES AUTOMOC ON)

# Biblioteca con todo menos main(): la enlazan la aplicación y los tests
add_library(edita_ui STATIC
    ui/AutoCompletion.cpp
    ui/AutoCompletion.h
    ui/ColumnEditorDialog.cpp
    ui/FindCharsDialog.cpp
    ui/FindCharsDialog.h
    ui/HashDialog.cpp
    ui/HashDialog.h
    ui/EditPanels.cpp
    ui/EditPanels.h
    ui/SpellCheck.cpp
    ui/SpellCheck.h
    ui/NonPrintingChars.inc
    ui/UrlLinks.cpp
    ui/UrlLinks.h
    ui/ColorPreview.cpp
    ui/CompareSession.cpp
    ui/AboutDialog.cpp
    ui/AboutDialog.h
    ui/ContextHelp.cpp
    ui/CsvColumns.cpp
    ui/CsvColumns.h
    ui/TodoPanel.cpp
    ui/TodoPanel.h
    ui/ContextHelp.h
    ui/CommandPalette.cpp
    ui/EolAnnotations.cpp
    ui/FileIcons.cpp
    ui/FindBar.cpp
    ui/GitBlame.cpp
    ui/GitChanges.cpp
    ui/GitStatus.cpp
    ui/NotificationBar.cpp
    ui/Breadcrumbs.cpp
    ui/QuickPicker.cpp
    ui/RainbowBrackets.cpp
    ui/RegexTester.cpp
    ui/RunDialog.cpp
    ui/LspManager.cpp
    ui/ManualWindow.cpp
    ui/ProblemsPanel.cpp
    ui/LocalHistoryPanel.cpp
    ui/TaskOutputPanel.cpp
    ui/TaskRunner.cpp
    ui/GitCommitPanel.cpp
    ui/Terminal.cpp
    ui/TerminalPanel.cpp
    ui/ScrollBarMarks.cpp
    ui/Snippets.cpp
    ui/ColumnEditorDialog.h
    ui/DocStatusBar.cpp
    ui/DocStatusBar.h
    ui/DocTabBar.cpp
    ui/DocTabBar.h
    ui/EditCommands.cpp
    ui/EditCommands.h
    ui/EditorPane.cpp
    ui/EditorPane.h
    ui/EditorView.cpp
    ui/EditorView.h
    ui/FindReplaceDialog.cpp
    ui/FindReplaceDialog.h
    ui/FunctionParser.cpp
    ui/FunctionParser.h
    ui/Indentation.cpp
    ui/Indentation.h
    ui/MacroSteps.cpp
    ui/MacroSteps.h
    ui/MainWindow.cpp
    ui/MainWindow.h
    ui/PreferencesDialog.cpp
    ui/PreferencesDialog.h
    ui/Printer.cpp
    ui/Printer.h
    ui/Panels.cpp
    ui/Panels.h
    ui/PluginManager.cpp
    ui/PluginManager.h
    ui/PluginsAdminDialog.cpp
    ui/RecipeCommands.cpp
    ui/PluginsAdminDialog.h
    ui/Prompter.cpp
    ui/Prompter.h
    ui/SearchResultsPanel.cpp
    ui/SearchResultsPanel.h
    ui/ShortcutMapperDialog.cpp
    ui/ShortcutMapperDialog.h
    ui/Shortcuts.cpp
    ui/Shortcuts.h
    ui/SingleInstance.cpp
    ui/SingleInstance.h
    ui/SmartHighlighter.cpp
    ui/SmartHighlighter.h
    ui/StickyScroll.cpp
    ui/StyleConfiguratorDialog.cpp
    ui/WelcomePage.cpp
    ui/WindowsDialog.cpp
    ui/StyleConfiguratorDialog.h
    ui/Appearance.cpp
    ui/Appearance.h
    ui/Icons.cpp
    ui/Icons.h
    ui/Translations.cpp
    ui/Translations.h
    ui/UserLanguageDialog.cpp
    ui/UserLanguageDialog.h
    ui/XmlTagMatcher.cpp
    ui/XmlTagMatcher.h)
target_link_libraries(edita_ui
    PUBLIC  edita_doc edita_syntax edita_search edita_lsp lexilla vterm Qt6::Widgets Qt6::PrintSupport Qt6::Network Qt6::Svg
    PRIVATE pugixml md4c edita_warnings $<$<PLATFORM_ID:Linux>:util>)
target_include_directories(edita_ui PUBLIC ${PROJECT_SOURCE_DIR}/plugin-sdk)
set_target_properties(edita_ui PROPERTIES AUTOMOC ON)
# Logo e ícono (resources/), dentro del binario
set(EDITA_ICON_SIZES 16 22 24 32 48 64 128 256 512)
set(EDITA_ICON_FILES "")
foreach(size IN LISTS EDITA_ICON_SIZES)
    list(APPEND EDITA_ICON_FILES icons/hicolor/${size}x${size}/apps/edita.png)
endforeach()
list(TRANSFORM EDITA_ICON_FILES PREPEND ${PROJECT_SOURCE_DIR}/resources/)
# Iconos de línea de la interfaz (se pintan con el color del tema, ui/Icons)
file(GLOB EDITA_UI_ICONS CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/resources/icons/ui/*.svg)
list(APPEND EDITA_ICON_FILES ${EDITA_UI_ICONS})
qt_add_resources(edita_ui edita_resources
    PREFIX /edita
    BASE ${PROJECT_SOURCE_DIR}/resources
    FILES ${PROJECT_SOURCE_DIR}/resources/logo.png ${EDITA_ICON_FILES})
# Las licencias para Ayuda › Acerca de (fase 91): la de Edita y los avisos que piden las
# licencias MIT, BSD y Boost de los componentes de third_party/
qt_add_resources(edita_ui edita_licenses
    PREFIX /edita
    BASE ${PROJECT_SOURCE_DIR}
    FILES ${PROJECT_SOURCE_DIR}/COPYING
          ${PROJECT_SOURCE_DIR}/third_party/scintilla/License.txt
          ${PROJECT_SOURCE_DIR}/third_party/lexilla/License.txt
          ${PROJECT_SOURCE_DIR}/third_party/pugixml/LICENSE.md
          ${PROJECT_SOURCE_DIR}/third_party/libvterm/LICENSE
          ${PROJECT_SOURCE_DIR}/third_party/md4c/LICENSE.md
          ${PROJECT_SOURCE_DIR}/resources/licenses/BSL-1.0.txt)

if(APPLE)
    target_sources(edita_ui PRIVATE ui/MacPasteboard.cpp ui/MacPasteboard.h)
endif()

add_executable(${EDITA_APP_ID} main.cpp)
target_link_libraries(${EDITA_APP_ID} PRIVATE edita_ui edita_warnings)
set_target_properties(${EDITA_APP_ID} PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR})
# macOS: un paquete Edita.app (packaging/macos/build-dmg.sh le añade datos, plugins y Qt)
if(APPLE)
    set_target_properties(${EDITA_APP_ID} PROPERTIES
        MACOSX_BUNDLE ON
        OUTPUT_NAME ${PROJECT_NAME}
        MACOSX_BUNDLE_INFO_PLIST ${PROJECT_SOURCE_DIR}/packaging/macos/Info.plist.in
        MACOSX_BUNDLE_BUNDLE_NAME ${PROJECT_NAME}
        MACOSX_BUNDLE_GUI_IDENTIFIER io.github.edita
        MACOSX_BUNDLE_ICON_FILE edita.icns
        MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION}
        MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION})
endif()

# Traducciones: el código está en inglés y translations/edita_<idioma>.ts trae cada
# idioma; edita_en.ts solo tiene las formas de plural del inglés (%n).
# "cmake --build build --target edita_lupdate" actualiza los .ts con los textos del código.
set(EDITA_TS_FILES ${PROJECT_SOURCE_DIR}/translations/edita_es.ts)
set(EDITA_TS_PLURALS ${PROJECT_SOURCE_DIR}/translations/edita_en.ts)
qt_add_lupdate(TS_FILES ${EDITA_TS_FILES}
    PLURALS_TS_FILE ${EDITA_TS_PLURALS}
    SOURCE_TARGETS edita_core edita_doc edita_syntax edita_search edita_lsp edita_ui ${EDITA_APP_ID}
    LUPDATE_TARGET edita_lupdate
    OPTIONS -no-obsolete -locations relative)
qt_add_lrelease(TS_FILES ${EDITA_TS_FILES} ${EDITA_TS_PLURALS}
    LRELEASE_TARGET edita_lrelease
    QM_FILES_OUTPUT_VARIABLE EDITA_QM_FILES)
qt_add_resources(edita_ui edita_translations
    PREFIX /edita/i18n
    BASE ${CMAKE_CURRENT_BINARY_DIR}
    FILES ${EDITA_QM_FILES})

install(TARGETS ${EDITA_APP_ID} RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR} BUNDLE DESTINATION .)
install(DIRECTORY ${PROJECT_SOURCE_DIR}/data/ DESTINATION ${CMAKE_INSTALL_DATADIR}/${EDITA_APP_ID})
# Menú del escritorio: <id>.desktop y el ícono <id>.png en el tema hicolor
configure_file(${PROJECT_SOURCE_DIR}/resources/edita.desktop.in ${CMAKE_CURRENT_BINARY_DIR}/${EDITA_DESKTOP_ID}.desktop @ONLY)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/${EDITA_DESKTOP_ID}.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
foreach(size IN LISTS EDITA_ICON_SIZES)
    install(FILES ${PROJECT_SOURCE_DIR}/resources/icons/hicolor/${size}x${size}/apps/edita.png
            DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/${size}x${size}/apps RENAME ${EDITA_DESKTOP_ID}.png)
endforeach()
# AppStream (fase 104): lo que muestran GNOME Software, KDE Discover y Flathub
configure_file(${PROJECT_SOURCE_DIR}/resources/edita.metainfo.xml.in ${CMAKE_CURRENT_BINARY_DIR}/${EDITA_METAINFO_ID}.metainfo.xml @ONLY)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/${EDITA_METAINFO_ID}.metainfo.xml DESTINATION ${CMAKE_INSTALL_DATADIR}/metainfo)
