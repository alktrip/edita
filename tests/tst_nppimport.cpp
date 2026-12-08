// This file is part of Edita.
// Copyright (C) 2026 Edita contributors
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Importar la configuración de Notepad++ (NppImport): encontrarla y mezclarla con la de Edita.
// La configuración de prueba (fixtures/nppimport) imita la de un Notepad++ bajo Wine.

#include "core/Macro.h"
#include "core/UserCommands.h"
#include "syntax/UserLanguages.h"
#include "ui/NppImport.h"
#include "ui/Shortcuts.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

#include <pugixml.hpp>

#include <string_view>

using namespace edita;
using nppimport::Item;

namespace {

const QString kFixture = QStringLiteral(EDITA_FIXTURES_DIR "/nppimport");
const QString kRoaming = kFixture + QStringLiteral("/AppData/Roaming/Notepad++");
const QString kProgram = kFixture + QStringLiteral("/Program Files/Notepad++");

const std::set<Item> kAll{Item::Shortcuts,   Item::Styles,       Item::Themes,        Item::UserLanguages,
                          Item::ContextMenu, Item::FunctionList, Item::AutoCompletion};

bool copyTree(const QString& from, const QString& to)
{
    QDirIterator it(from, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString file = it.next();
        const QString target = QDir(to).filePath(QDir(from).relativeFilePath(file));
        if (!QDir().mkpath(QFileInfo(target).absolutePath()) || !QFile::copy(file, target))
            return false;
    }
    return true;
}

QByteArray readAll(const QString& path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

bool writeAll(const QString& path, const QByteArray& data)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(data) == data.size();
}

const SavedMacro* macro(const std::vector<SavedMacro>& macros, const QString& name)
{
    for (const SavedMacro& m : macros) {
        if (m.name == name)
            return &m;
    }
    return nullptr;
}

const UserCommand* command(const std::vector<UserCommand>& commands, const QString& name)
{
    for (const UserCommand& c : commands) {
        if (c.name == name)
            return &c;
    }
    return nullptr;
}

} // namespace

class TestNppImport : public QObject
{
    Q_OBJECT

    QTemporaryDir _tmp;

    // La configuración de Edita antes de importar: un atajo, una macro y una orden propios,
    // y la orden de N++ que Edita adapta a Linux
    QString editaConfig(const QString& name)
    {
        const QString dir = _tmp.filePath(name);
        QDir().mkpath(dir);
        const QString shortcuts = QDir(dir).filePath(QStringLiteral("shortcuts.xml"));
        SavedMacro own;
        own.name = QStringLiteral("Edita macro");
        SavedMacro trim = defaultTrimAndSaveMacro();
        writeMacros(shortcuts, {trim, own});
        writeUserCommands(shortcuts, defaultUserCommands(QStringLiteral("/usr/bin/edita")));
        ShortcutsConfig config;
        config.edita[QStringLiteral("actionCommandPalette")] = KeyCombo{true, false, true, 80};
        config.internal[41001] = KeyCombo{true, true, false, 78};
        writeShortcuts(shortcuts, config);
        writeAll(QDir(dir).filePath(QStringLiteral("stylers.xml")), "<NotepadPlus><LexerStyles/><GlobalStyles/></NotepadPlus>\n");
        return dir;
    }

private slots:
    void initTestCase()
    {
        QVERIFY(_tmp.isValid());
        qunsetenv("WINEPREFIX"); // detect() no debe ver el Wine de quien corre las pruebas
    }

    void windowsOnlyCommands()
    {
        QVERIFY(nppimport::isWindowsOnlyCommand(QStringLiteral("explorer.exe /select,\"$(FULL_CURRENT_PATH)\"")));
        QVERIFY(nppimport::isWindowsOnlyCommand(QStringLiteral("\"C:\\Program Files\\Editor\\editor\" x")));
        QVERIFY(nppimport::isWindowsOnlyCommand(QStringLiteral("cmd /c build.bat")));
        QVERIFY(nppimport::isWindowsOnlyCommand(QStringLiteral("%COMSPEC% /k cd $(CURRENT_DIRECTORY)")));
        QVERIFY(nppimport::isWindowsOnlyCommand(QStringLiteral("powershell -File run.ps1")));
        QVERIFY(nppimport::isWindowsOnlyCommand(QStringLiteral("\\\\server\\share\\tool $(FILE_NAME)")));
        QVERIFY(!nppimport::isWindowsOnlyCommand(QStringLiteral("https://www.php.net/$(CURRENT_WORD)")));
        QVERIFY(!nppimport::isWindowsOnlyCommand(QStringLiteral("python3 \"$(FULL_CURRENT_PATH)\"")));
        QVERIFY(!nppimport::isWindowsOnlyCommand(QStringLiteral("$(NPP_FULL_FILE_PATH) $(CURRENT_WORD) -nosession -multiInst")));
        QVERIFY(!nppimport::isWindowsOnlyCommand(QStringLiteral("xdg-open \"$(CURRENT_DIRECTORY)\"")));
    }

    void looksLikeConfig()
    {
        QVERIFY(nppimport::looksLikeConfig(kRoaming));
        QVERIFY(!nppimport::looksLikeConfig(kProgram));
        QVERIFY(!nppimport::looksLikeConfig(_tmp.filePath(QStringLiteral("does-not-exist"))));
        QVERIFY(!nppimport::looksLikeConfig(QStringLiteral(EDITA_FIXTURES_DIR "/encoding")));
    }

    void scanCountsWhatCanBeImported()
    {
        const nppimport::Source source = nppimport::scan(kRoaming, kProgram);
        QCOMPARE(source.dir, QDir::cleanPath(kRoaming));
        QCOMPARE(source.macros, 2);
        QCOMPARE(source.runCommands, 3); // PHP, Chrome y Python
        QCOMPARE(source.windowsRunCommands, 2);
        QCOMPARE(source.shortcuts, 3); // un menú, un plugin y uno de Scintilla
        QVERIFY(source.styles);
        QVERIFY(source.contextMenu);
        // Monokai lo trae Edita (más nuevo); Broken.xml no es un tema
        QCOMPARE(source.themes, QStringList{QStringLiteral("My Fixture Theme.xml")});
        // El Markdown preinstalado de N++ también lo trae Edita
        QCOMPARE(source.userLanguages, (QStringList{QStringLiteral("userDefineLang.xml"), QStringLiteral("userDefineLangs/Fixture B.xml")}));
        QCOMPARE(source.functionList, QStringList{QStringLiteral("fixture.xml")});
        QCOMPARE(source.autoCompletion, QStringList{QStringLiteral("fixturelang.xml")});
        for (Item item : kAll)
            QVERIFY(source.has(item));
        QVERIFY(!source.isEmpty());

        // Sin carpeta del programa: no hay archivos de API (no están en %APPDATA%)
        QVERIFY(nppimport::scan(kRoaming).autoCompletion.isEmpty());
        QVERIFY(!nppimport::scan(kRoaming).has(Item::AutoCompletion));

        const nppimport::Source empty = nppimport::scan(_tmp.filePath(QStringLiteral("does-not-exist")));
        QVERIFY(empty.isEmpty());
    }

    void detectsWineAndWindows()
    {
        const QString home = _tmp.filePath(QStringLiteral("home"));
        const QString prefix = QDir(home).filePath(QStringLiteral(".wine/drive_c"));
        QVERIFY(copyTree(kRoaming, prefix + QStringLiteral("/users/bob/AppData/Roaming/Notepad++")));
        QVERIFY(copyTree(kProgram, prefix + QStringLiteral("/Program Files/Notepad++")));
        // Un prefijo de Bottles con el Notepad++ de 32 bits
        const QString bottle = QDir(home).filePath(QStringLiteral(".local/share/bottles/bottles/Editors/drive_c"));
        QVERIFY(writeAll(bottle + QStringLiteral("/users/bob/AppData/Roaming/Notepad++/stylers.xml"), readAll(kRoaming + QStringLiteral("/stylers.xml"))));
        QVERIFY(copyTree(kProgram, bottle + QStringLiteral("/Program Files (x86)/Notepad++")));
        // Un usuario de Wine sin Notepad++: no cuenta
        QVERIFY(QDir().mkpath(prefix + QStringLiteral("/users/Public/AppData/Roaming")));
        // Una partición de Windows montada
        const QString media = _tmp.filePath(QStringLiteral("media/ana"));
        QVERIFY(writeAll(media + QStringLiteral("/OS/Users/ana/AppData/Roaming/Notepad++/shortcuts.xml"), readAll(kRoaming + QStringLiteral("/shortcuts.xml"))));
        QVERIFY(writeAll(media + QStringLiteral("/DATA/notes.txt"), "x"));

        const std::vector<nppimport::Source> found = nppimport::detect(home, {media});
        QCOMPARE(found.size(), size_t(3));
        QStringList dirs;
        for (const nppimport::Source& s : found)
            dirs << s.dir;
        QVERIFY(dirs.contains(QDir::cleanPath(prefix + QStringLiteral("/users/bob/AppData/Roaming/Notepad++"))));
        QVERIFY(dirs.contains(QDir::cleanPath(bottle + QStringLiteral("/users/bob/AppData/Roaming/Notepad++"))));
        QVERIFY(dirs.contains(QDir::cleanPath(media + QStringLiteral("/OS/Users/ana/AppData/Roaming/Notepad++"))));
        for (const nppimport::Source& s : found) {
            QVERIFY(!s.label.isEmpty());
            if (s.dir.contains(QLatin1String("/.wine/"))) {
                QCOMPARE(s.programDir, QDir::cleanPath(prefix + QStringLiteral("/Program Files/Notepad++")));
                QCOMPARE(s.autoCompletion, QStringList{QStringLiteral("fixturelang.xml")});
            } else if (s.dir.contains(QLatin1String("bottles"))) {
                QCOMPARE(s.programDir, QDir::cleanPath(bottle + QStringLiteral("/Program Files (x86)/Notepad++")));
            }
        }
        QVERIFY(nppimport::detect(_tmp.filePath(QStringLiteral("nobody")), {_tmp.filePath(QStringLiteral("nothing"))}).empty());
    }

    void importsEverything()
    {
        const QString config = editaConfig(QStringLiteral("all"));
        const QByteArray oldStylers = readAll(QDir(config).filePath(QStringLiteral("stylers.xml")));
        const nppimport::Report report = nppimport::run(nppimport::scan(kRoaming, kProgram), kAll, config);
        QVERIFY2(report.problems.isEmpty(), qPrintable(report.problems.join(QLatin1Char('\n'))));
        QVERIFY(report.needsRestart);
        QVERIFY(!report.imported.isEmpty());

        // shortcuts.xml mezclado
        const QString shortcuts = QDir(config).filePath(QStringLiteral("shortcuts.xml"));
        std::vector<SavedMacro> macros;
        QVERIFY(readMacros(shortcuts, macros));
        QVERIFY(macro(macros, QStringLiteral("Edita macro")));                    // la de Edita sigue
        QVERIFY(macro(macros, QStringLiteral("Wrap in quotes")));                 // la nueva llega
        QCOMPARE(macro(macros, QStringLiteral("Wrap in quotes"))->key, 81);
        QCOMPARE(macro(macros, QStringLiteral("Trim Trailing Space and Save"))->key, 84); // la de N++ gana
        QCOMPARE(macro(macros, QStringLiteral("Trim Trailing Space and Save"))->steps.size(), size_t(1));

        std::vector<UserCommand> commands;
        QVERIFY(readUserCommands(shortcuts, commands));
        QVERIFY(command(commands, QStringLiteral("Run with Python")));
        QVERIFY(command(commands, QStringLiteral("Launch in Chrome")));
        QVERIFY(!command(commands, QStringLiteral("Open in Explorer")));
        QVERIFY(!command(commands, QStringLiteral("Open with editor")));
        // La de Edita para Linux se queda: la de N++ con el mismo nombre no la pisa
        QVERIFY(command(commands, QStringLiteral("Open selected file path in new instance"))->command.contains(QLatin1String("/usr/bin/edita")));
        QCOMPARE(std::count_if(commands.begin(), commands.end(), [](const UserCommand& c) { return c.name == QLatin1String("Get PHP help"); }), 1);

        ShortcutsConfig keys;
        QVERIFY(readShortcuts(shortcuts, keys));
        QCOMPARE(keys.internal[42079], (KeyCombo{true, false, true, 85}));
        QCOMPARE(keys.internal[41001], (KeyCombo{true, true, false, 78})); // el de Edita sigue
        QCOMPARE(keys.edita[QStringLiteral("actionCommandPalette")], (KeyCombo{true, false, true, 80}));
        QCOMPARE(keys.plugins.size(), size_t(1));
        QCOMPARE(keys.plugins[0].module, QStringLiteral("mimeTools.so"));
        QCOMPARE(keys.plugins[0].index, 0);
        QCOMPARE(keys.scintilla[2469].front(), (KeyCombo{true, false, true, 68}));

        // stylers.xml y contextMenu.xml reemplazados, con copia del stylers.xml de antes
        QCOMPARE(readAll(QDir(config).filePath(QStringLiteral("stylers.xml"))), readAll(kRoaming + QStringLiteral("/stylers.xml")));
        QCOMPARE(readAll(QDir(config).filePath(QStringLiteral("contextMenu.xml"))), readAll(kRoaming + QStringLiteral("/contextMenu.xml")));
        QVERIFY(report.backupDir.startsWith(QDir(config).filePath(QStringLiteral("npp-import/"))));
        QCOMPARE(readAll(QDir(report.backupDir).filePath(QStringLiteral("stylers.xml"))), oldStylers);
        QVERIFY(QFile::exists(QDir(report.backupDir).filePath(QStringLiteral("shortcuts.xml"))));
        QVERIFY(!QFile::exists(QDir(report.backupDir).filePath(QStringLiteral("contextMenu.xml")))); // no había

        // Temas: el nuevo sí; Monokai no (lo trae Edita)
        QVERIFY(QFile::exists(QDir(config).filePath(QStringLiteral("themes/My Fixture Theme.xml"))));
        QVERIFY(!QFile::exists(QDir(config).filePath(QStringLiteral("themes/Monokai.xml"))));
        QVERIFY(!QFile::exists(QDir(config).filePath(QStringLiteral("themes/Broken.xml"))));

        // Lenguajes
        UserLanguages udl;
        udl.load(config);
        QVERIFY(udl.find(QStringLiteral("Fixture Lang A")));
        QVERIFY(udl.find(QStringLiteral("Fixture Lang B")));
        QVERIFY(udl.find(QStringLiteral("Fixture Lang A"))->sourceFile.startsWith(QDir(config).filePath(QStringLiteral("userDefineLangs/"))));
        QVERIFY(!QFile::exists(QDir(config).filePath(QStringLiteral("userDefineLangs/markdown._preinstalled.udl.xml"))));

        // Lista de funciones: el analizador propio y su asociación, sobre el mapa de Edita
        QVERIFY(QFile::exists(QDir(config).filePath(QStringLiteral("functionList/fixture.xml"))));
        QVERIFY(!QFile::exists(QDir(config).filePath(QStringLiteral("functionList/python.xml"))));
        pugi::xml_document map;
        QVERIFY(map.load_file(QFile::encodeName(QDir(config).filePath(QStringLiteral("functionList/overrideMap.xml"))).constData()));
        int fixtureLinks = 0;
        bool krl = false;
        for (const pugi::xml_node a : map.child("NotepadPlus").child("functionList").child("associationMap").children("association")) {
            const std::string id = a.attribute("id").as_string();
            if (id == "fixture.xml")
                ++fixtureLinks;
            krl = krl || (id == "krl.xml" && std::string_view(a.attribute("userDefinedLangName").as_string()) == "KRL");
            QVERIFY(id != "python.xml"); // la asociación de N++ a un analizador que no se importó, no
            QVERIFY(!(a.attribute("langID").as_int(-1) == 0 && id != "fixture.xml")); // langID 0, reasignado
        }
        QCOMPARE(fixtureLinks, 2);
        QVERIFY(krl); // el resto, el mapa de Edita

        // API
        QVERIFY(QFile::exists(QDir(config).filePath(QStringLiteral("autoCompletion/fixturelang.xml"))));
        QVERIFY(!QFile::exists(QDir(config).filePath(QStringLiteral("autoCompletion/python.xml"))));

        // Lo que no se importó, con su motivo
        const QString skipped = report.skipped.join(QLatin1Char('\n'));
        QVERIFY2(skipped.contains(QLatin1String("Open in Explorer")), qPrintable(skipped));
        QVERIFY2(skipped.contains(QLatin1String("Monokai")), qPrintable(skipped));
        QVERIFY2(skipped.contains(QLatin1String("Broken")), qPrintable(skipped));
    }

    void importingTwiceChangesNothing()
    {
        const QString config = editaConfig(QStringLiteral("twice"));
        const nppimport::Source source = nppimport::scan(kRoaming, kProgram);
        nppimport::run(source, kAll, config);
        std::vector<SavedMacro> first;
        std::vector<UserCommand> firstCommands;
        ShortcutsConfig firstKeys;
        const QString shortcuts = QDir(config).filePath(QStringLiteral("shortcuts.xml"));
        readMacros(shortcuts, first);
        readUserCommands(shortcuts, firstCommands);
        readShortcuts(shortcuts, firstKeys);
        const QByteArray map = readAll(QDir(config).filePath(QStringLiteral("functionList/overrideMap.xml")));

        const nppimport::Report again = nppimport::run(source, kAll, config);
        QVERIFY(again.problems.isEmpty());
        std::vector<SavedMacro> second;
        std::vector<UserCommand> secondCommands;
        ShortcutsConfig secondKeys;
        readMacros(shortcuts, second);
        readUserCommands(shortcuts, secondCommands);
        readShortcuts(shortcuts, secondKeys);
        QCOMPARE(second, first);
        QCOMPARE(secondCommands.size(), firstCommands.size());
        QCOMPARE(secondKeys, firstKeys);
        QCOMPARE(readAll(QDir(config).filePath(QStringLiteral("functionList/overrideMap.xml"))), map);
        UserLanguages udl;
        udl.load(config);
        QCOMPARE(std::count_if(udl.languages().begin(), udl.languages().end(),
                               [](const UserLanguage& l) { return l.name == QLatin1String("Fixture Lang A"); }),
                 1);
    }

    void onlyTheChosenParts()
    {
        const QString config = editaConfig(QStringLiteral("themes-only"));
        const QByteArray before = readAll(QDir(config).filePath(QStringLiteral("shortcuts.xml")));
        const nppimport::Report report = nppimport::run(nppimport::scan(kRoaming, kProgram), {Item::Themes}, config);
        QVERIFY(report.problems.isEmpty());
        QVERIFY(!report.needsRestart); // un tema nuevo aparece en el menú sin reiniciar
        QVERIFY(report.backupDir.isEmpty());
        QVERIFY(QFile::exists(QDir(config).filePath(QStringLiteral("themes/My Fixture Theme.xml"))));
        QCOMPARE(readAll(QDir(config).filePath(QStringLiteral("shortcuts.xml"))), before);
        QVERIFY(!QFile::exists(QDir(config).filePath(QStringLiteral("contextMenu.xml"))));
        QVERIFY(!QDir(QDir(config).filePath(QStringLiteral("userDefineLangs"))).exists());
    }

    void freshConfigWithoutShortcuts()
    {
        // La primera vez, antes de que Edita cree shortcuts.xml
        const QString config = _tmp.filePath(QStringLiteral("fresh"));
        QDir().mkpath(config);
        const nppimport::Report report = nppimport::run(nppimport::scan(kRoaming, kProgram), {Item::Shortcuts}, config);
        QVERIFY2(report.problems.isEmpty(), qPrintable(report.problems.join(QLatin1Char('\n'))));
        std::vector<SavedMacro> macros;
        QVERIFY(readMacros(QDir(config).filePath(QStringLiteral("shortcuts.xml")), macros));
        QCOMPARE(macros.size(), size_t(2));
        QVERIFY(report.backupDir.isEmpty()); // nada que copiar
    }

    void brokenFilesAreReported()
    {
        // Un shortcuts.xml o stylers.xml dañado no se importa ni estropea los de Edita
        const QString npp = _tmp.filePath(QStringLiteral("broken-npp"));
        QVERIFY(writeAll(QDir(npp).filePath(QStringLiteral("shortcuts.xml")), "<NotepadPlus><Macros><Macro name="));
        QVERIFY(writeAll(QDir(npp).filePath(QStringLiteral("stylers.xml")), "not xml"));
        QVERIFY(writeAll(QDir(npp).filePath(QStringLiteral("contextMenu.xml")), "<NotepadPlus/>"));
        const QString config = editaConfig(QStringLiteral("broken"));
        const QByteArray shortcuts = readAll(QDir(config).filePath(QStringLiteral("shortcuts.xml")));
        const QByteArray stylers = readAll(QDir(config).filePath(QStringLiteral("stylers.xml")));
        const nppimport::Report report = nppimport::run(nppimport::scan(npp), kAll, config);
        QCOMPARE(report.problems.size(), 3);
        QCOMPARE(readAll(QDir(config).filePath(QStringLiteral("shortcuts.xml"))), shortcuts);
        QCOMPARE(readAll(QDir(config).filePath(QStringLiteral("stylers.xml"))), stylers);
        QVERIFY(!QFile::exists(QDir(config).filePath(QStringLiteral("contextMenu.xml"))));
    }
};

QTEST_GUILESS_MAIN(TestNppImport)
#include "tst_nppimport.moc"
