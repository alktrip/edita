// This file is part of Edita.
// Copyright (C) 2026 Edita contributors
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

#include "ui/NppImport.h"

#include "core/Macro.h"
#include "core/Paths.h"
#include "core/UserCommands.h"
#include "syntax/UserLanguages.h"
#include "ui/Shortcuts.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>

#include <pugixml.hpp>

#include <algorithm>
#include <functional>
#include <string_view>

namespace edita::nppimport {

namespace {

// Los textos van con QCoreApplication::translate("NppImport", …) escrito en cada llamada, para que
// lupdate los encuentre con su contexto (y con %n, en plural)

const QString kShortcuts = QStringLiteral("shortcuts.xml");
const QString kStylers = QStringLiteral("stylers.xml");
const QString kContextMenu = QStringLiteral("contextMenu.xml");
const QString kOverrideMap = QStringLiteral("overrideMap.xml");

bool loadXml(const QString& path, pugi::xml_document& doc)
{
    return doc.load_file(QFile::encodeName(path).constData());
}

// ¿Un archivo con ese nombre ya viene con Edita? (themes/Monokai.xml, functionList/python.xml…)
bool bundled(const QString& relativePath)
{
    return !paths::findDataFile(relativePath).isEmpty();
}

QStringList xmlFiles(const QString& dir)
{
    return QDir(dir).entryList({QStringLiteral("*.xml")}, QDir::Files, QDir::Name | QDir::IgnoreCase);
}

// Los archivos de una carpeta que se importarían y los que no, con el motivo
struct Classified
{
    QStringList import;
    QStringList skipped;
};

Classified classify(const QString& dir, const QString& dataFolder, const std::function<bool(const QString&)>& valid,
                    const QString& invalidReason, const QStringList& ignore = {})
{
    Classified result;
    for (const QString& name : xmlFiles(dir)) {
        if (ignore.contains(name, Qt::CaseInsensitive))
            continue;
        if (bundled(dataFolder + QLatin1Char('/') + name))
            result.skipped << QCoreApplication::translate("NppImport", "%1: Edita already includes it, in a newer version").arg(name);
        else if (!valid(QDir(dir).filePath(name)))
            result.skipped << invalidReason.arg(name);
        else
            result.import << name;
    }
    return result;
}

bool isTheme(const QString& path)
{
    pugi::xml_document doc;
    return loadXml(path, doc) && doc.child("NotepadPlus").child("LexerStyles");
}

bool isFunctionParser(const QString& path)
{
    pugi::xml_document doc;
    return loadXml(path, doc) && doc.child("NotepadPlus").child("functionList").child("parser");
}

bool isApiFile(const QString& path)
{
    pugi::xml_document doc;
    return loadXml(path, doc) && doc.child("NotepadPlus").child("AutoComplete");
}

Classified themes(const Source& s)
{
    return classify(QDir(s.dir).filePath(QStringLiteral("themes")), QStringLiteral("themes"), isTheme,
                    QCoreApplication::translate("NppImport", "%1: it is not a style theme"));
}

Classified functionParsers(const Source& s)
{
    return classify(QDir(s.dir).filePath(QStringLiteral("functionList")), QStringLiteral("functionList"), isFunctionParser,
                    QCoreApplication::translate("NppImport", "%1: it is not a Function List parser"), {kOverrideMap});
}

QString apiDir(const Source& s)
{
    return QDir(s.programDir.isEmpty() ? s.dir : s.programDir).filePath(QStringLiteral("autoCompletion"));
}

Classified apiFiles(const Source& s)
{
    return classify(apiDir(s), QStringLiteral("autoCompletion"), isApiFile, QCoreApplication::translate("NppImport", "%1: it is not an auto-completion file"));
}

// userDefineLang.xml y userDefineLangs\*.xml (relativos a la carpeta), sin los preinstalados que
// también trae Edita
Classified userLanguageFiles(const QString& dir)
{
    Classified result;
    if (QFileInfo(QDir(dir).filePath(QStringLiteral("userDefineLang.xml"))).isFile())
        result.import << QStringLiteral("userDefineLang.xml");
    for (const QString& name : xmlFiles(QDir(dir).filePath(QStringLiteral("userDefineLangs")))) {
        if (bundled(QStringLiteral("userDefineLangs/") + name))
            result.skipped << QCoreApplication::translate("NppImport", "%1: Edita already includes it, in a newer version").arg(name);
        else
            result.import << QStringLiteral("userDefineLangs/") + name;
    }
    return result;
}

// --- Copias de seguridad ---------------------------------------------------------------------

class Backup
{
public:
    explicit Backup(const QString& configDir)
        : _configDir(configDir)
    {
    }

    // Copia <configDir>/<relative> antes de cambiarlo (si existe)
    bool save(const QString& relative)
    {
        const QString file = QDir(_configDir).filePath(relative);
        if (!QFileInfo(file).isFile())
            return true;
        if (_dir.isEmpty()) {
            const QString stamp = QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd-HHmmss"));
            QString dir = QDir(_configDir).filePath(QStringLiteral("npp-import/") + stamp);
            for (int n = 2; QFileInfo::exists(dir); ++n)
                dir = QDir(_configDir).filePath(QStringLiteral("npp-import/%1-%2").arg(stamp).arg(n));
            if (!QDir().mkpath(dir))
                return false;
            _dir = dir;
        }
        const QString target = QDir(_dir).filePath(relative);
        QDir().mkpath(QFileInfo(target).absolutePath());
        QFile::remove(target);
        return QFile::copy(file, target);
    }

    QString dir() const { return _dir; }

private:
    QString _configDir;
    QString _dir;
};

// Copia `from` a `to`, reemplazándolo
bool copyFile(const QString& from, const QString& to)
{
    QDir().mkpath(QFileInfo(to).absolutePath());
    const QString temporary = to + QStringLiteral(".importing");
    QFile::remove(temporary);
    if (!QFile::copy(from, temporary))
        return false;
    QFile::remove(to);
    return QFile::rename(temporary, to);
}

QString moduleForLinux(QString module)
{
    // mimeTools.dll → mimeTools.so: los plugins compilados para Edita
    if (module.endsWith(QLatin1String(".dll"), Qt::CaseInsensitive))
        module = module.left(module.size() - 4) + QStringLiteral(".so");
    return module;
}

// --- Las partes ------------------------------------------------------------------------------

void importShortcuts(const Source& source, const QString& configDir, Backup& backup, Report& report)
{
    const QString from = QDir(source.dir).filePath(kShortcuts);
    const QString to = QDir(configDir).filePath(kShortcuts);
    std::vector<SavedMacro> nppMacros;
    std::vector<UserCommand> nppCommands;
    ShortcutsConfig nppKeys;
    if (!readMacros(from, nppMacros) || !readUserCommands(from, nppCommands) || !readShortcuts(from, nppKeys)) {
        report.problems << QCoreApplication::translate("NppImport", "%1: it cannot be read").arg(QDir::toNativeSeparators(from));
        return;
    }
    std::vector<SavedMacro> macros;
    std::vector<UserCommand> commands;
    ShortcutsConfig keys;
    if (!readMacros(to, macros) || !readUserCommands(to, commands) || !readShortcuts(to, keys)) {
        report.problems << QCoreApplication::translate("NppImport", "%1: Edita's file cannot be read; nothing was changed").arg(QDir::toNativeSeparators(to));
        return;
    }
    if (!backup.save(kShortcuts)) {
        report.problems << QCoreApplication::translate("NppImport", "Cannot back up %1").arg(kShortcuts);
        return;
    }

    // Macros: las de N++ sustituyen a las de Edita con el mismo nombre
    for (const SavedMacro& m : nppMacros) {
        auto it = std::find_if(macros.begin(), macros.end(), [&](const SavedMacro& own) { return own.name == m.name; });
        if (it != macros.end())
            *it = m;
        else
            macros.push_back(m);
    }
    // Órdenes de Ejecutar: las de Edita con el mismo nombre se quedan (las de serie de N++ ya
    // están adaptadas a Linux); las de Windows no se importan
    int addedCommands = 0;
    for (const UserCommand& c : nppCommands) {
        if (isWindowsOnlyCommand(c.command)) {
            report.skipped << QCoreApplication::translate("NppImport", "Run command \"%1\": it only works on Windows (%2)").arg(c.name, c.command);
            continue;
        }
        if (std::any_of(commands.begin(), commands.end(), [&](const UserCommand& own) { return own.name == c.name; }))
            continue;
        commands.push_back(c);
        ++addedCommands;
    }
    // Atajos: los cambiados en N++ ganan
    for (const auto& [id, combo] : nppKeys.internal)
        keys.internal[id] = combo;
    for (const auto& [id, combos] : nppKeys.scintilla)
        keys.scintilla[id] = combos;
    for (PluginShortcut p : nppKeys.plugins) {
        p.module = moduleForLinux(p.module);
        auto it = std::find_if(keys.plugins.begin(), keys.plugins.end(),
                               [&](const PluginShortcut& own) { return own.module == p.module && own.index == p.index; });
        if (it != keys.plugins.end())
            *it = p;
        else
            keys.plugins.push_back(p);
    }

    if (!writeMacros(to, macros) || !writeUserCommands(to, commands) || !writeShortcuts(to, keys)) {
        report.problems << QCoreApplication::translate("NppImport", "Cannot write %1").arg(QDir::toNativeSeparators(to));
        return;
    }
    report.imported << QCoreApplication::translate("NppImport", "%n macro(s)", nullptr, static_cast<int>(nppMacros.size()))
                    << QCoreApplication::translate("NppImport", "%n Run command(s)", nullptr, addedCommands)
                    << QCoreApplication::translate(
                           "NppImport", "%n shortcut(s)", nullptr,
                           static_cast<int>(nppKeys.internal.size() + nppKeys.scintilla.size() + nppKeys.plugins.size()));
    report.needsRestart = true;
}

// stylers.xml o contextMenu.xml: se reemplazan, si el de N++ se puede leer
void replaceFile(const Source& source, const QString& name, const char* child, const QString& what,
                 const QString& configDir, Backup& backup, Report& report)
{
    const QString from = QDir(source.dir).filePath(name);
    pugi::xml_document doc;
    if (!loadXml(from, doc) || !doc.child("NotepadPlus").child(child)) {
        report.problems << QCoreApplication::translate("NppImport", "%1: it cannot be read").arg(QDir::toNativeSeparators(from));
        return;
    }
    if (!backup.save(name) || !copyFile(from, QDir(configDir).filePath(name))) {
        report.problems << QCoreApplication::translate("NppImport", "Cannot write %1").arg(name);
        return;
    }
    report.imported << what;
    report.needsRestart = true;
}

void copyFiles(const QString& fromDir, const QStringList& names, const QString& toFolder, const QString& configDir,
               Backup& backup, Report& report)
{
    for (const QString& name : names) {
        const QString relative = toFolder + QLatin1Char('/') + name;
        if (!backup.save(relative) || !copyFile(QDir(fromDir).filePath(name), QDir(configDir).filePath(relative)))
            report.problems << QCoreApplication::translate("NppImport", "Cannot write %1").arg(relative);
    }
}

void importUserLanguages(const Source& source, const QString& configDir, Report& report)
{
    UserLanguages languages;
    languages.load(configDir);
    QStringList imported;
    for (const QString& relative : userLanguageFiles(source.dir).import) {
        QString error;
        if (!languages.importFile(QDir(source.dir).filePath(relative), &imported, &error))
            report.problems << error;
    }
    if (!imported.isEmpty())
        report.imported << QCoreApplication::translate("NppImport", "User defined languages: %1").arg(imported.join(QStringLiteral(", ")));
}

// Las asociaciones de overrideMap.xml de N++ que llevan a un analizador importado, sobre el mapa
// de Edita (el del usuario o el que trae Edita)
void mergeOverrideMap(const Source& source, const QStringList& parsers, const QString& configDir, Backup& backup,
                      Report& report)
{
    pugi::xml_document npp;
    if (!loadXml(QDir(source.dir).filePath(QStringLiteral("functionList/")) + kOverrideMap, npp))
        return;
    const QString relative = QStringLiteral("functionList/") + kOverrideMap;
    const QString target = QDir(configDir).filePath(relative);
    pugi::xml_document map;
    if (!loadXml(target, map) && !loadXml(paths::findDataFile(relative), map)) {
        map.reset();
        map.append_child("NotepadPlus").append_child("functionList").append_child("associationMap");
    }
    pugi::xml_node associations = map.child("NotepadPlus").child("functionList").child("associationMap");
    if (!associations) {
        report.problems << QCoreApplication::translate("NppImport", "%1: it cannot be read").arg(relative);
        return;
    }
    bool changed = false;
    for (const pugi::xml_node a : npp.child("NotepadPlus").child("functionList").child("associationMap").children("association")) {
        const QString id = QString::fromUtf8(a.attribute("id").as_string(""));
        if (!parsers.contains(id))
            continue;
        const pugi::xml_attribute lang = a.attribute("langID");
        const pugi::xml_attribute udl = a.attribute("userDefinedLangName");
        if (!lang && !udl)
            continue;
        pugi::xml_node existing;
        for (const pugi::xml_node own : associations.children("association")) {
            if ((lang && own.attribute("langID") && own.attribute("langID").as_int() == lang.as_int())
                || (udl && std::string_view(own.attribute("userDefinedLangName").as_string()) == udl.as_string())) {
                existing = own;
                break;
            }
        }
        if (existing) {
            if (std::string_view(existing.attribute("id").as_string()) != a.attribute("id").as_string()) {
                existing.attribute("id").set_value(a.attribute("id").as_string());
                changed = true;
            }
        } else {
            associations.append_copy(a);
            changed = true;
        }
    }
    if (!changed)
        return;
    QDir().mkpath(QFileInfo(target).absolutePath());
    if (!backup.save(relative) || !map.save_file(QFile::encodeName(target).constData(), "\t"))
        report.problems << QCoreApplication::translate("NppImport", "Cannot write %1").arg(relative);
}

} // namespace

// --- Source ----------------------------------------------------------------------------------

bool Source::has(Item item) const
{
    switch (item) {
    case Item::Shortcuts: return shortcutsFile;
    case Item::Styles: return styles;
    case Item::Themes: return !themes.isEmpty();
    case Item::UserLanguages: return !userLanguages.isEmpty();
    case Item::ContextMenu: return contextMenu;
    case Item::FunctionList: return !functionList.isEmpty();
    case Item::AutoCompletion: return !autoCompletion.isEmpty();
    }
    return false;
}

bool Source::isEmpty() const
{
    for (Item item : {Item::Shortcuts, Item::Styles, Item::Themes, Item::UserLanguages, Item::ContextMenu,
                      Item::FunctionList, Item::AutoCompletion}) {
        if (has(item))
            return false;
    }
    return true;
}

bool looksLikeConfig(const QString& dir)
{
    const QDir d(dir);
    for (const char* file : {"config.xml", "shortcuts.xml", "stylers.xml", "userDefineLang.xml", "contextMenu.xml", "session.xml"}) {
        if (QFileInfo(d.filePath(QLatin1String(file))).isFile())
            return true;
    }
    return QFileInfo(d.filePath(QStringLiteral("userDefineLangs"))).isDir() || QFileInfo(d.filePath(QStringLiteral("themes"))).isDir();
}

bool isWindowsOnlyCommand(const QString& command)
{
    // Un programa de Windows (.exe, .bat…), una unidad (C:\), una ruta de red (\\servidor) o
    // una variable de entorno de Windows (%COMSPEC%)
    static const QRegularExpression windows(
        QStringLiteral(R"((\.(exe|bat|cmd|com|ps1|vbs)\b)|(\b[A-Za-z]:\\)|(^|[\s"])\\\\\w|%\w+%|^\s*(cmd|powershell)\b)"),
        QRegularExpression::CaseInsensitiveOption);
    return windows.match(command).hasMatch();
}

Source scan(const QString& dir, const QString& programDir)
{
    Source s;
    s.dir = QDir::cleanPath(dir);
    s.programDir = programDir.isEmpty() ? QString() : QDir::cleanPath(programDir);
    s.label = QDir::toNativeSeparators(s.dir);
    const QDir d(s.dir);

    const QString shortcuts = d.filePath(kShortcuts);
    s.shortcutsFile = QFileInfo(shortcuts).isFile();
    std::vector<SavedMacro> macros;
    std::vector<UserCommand> commands;
    ShortcutsConfig keys;
    if (s.shortcutsFile && readMacros(shortcuts, macros) && readUserCommands(shortcuts, commands) && readShortcuts(shortcuts, keys)) {
        s.macros = static_cast<int>(macros.size());
        s.windowsRunCommands = static_cast<int>(
            std::count_if(commands.begin(), commands.end(), [](const UserCommand& c) { return isWindowsOnlyCommand(c.command); }));
        s.runCommands = static_cast<int>(commands.size()) - s.windowsRunCommands;
        s.shortcuts = static_cast<int>(keys.internal.size() + keys.plugins.size() + keys.scintilla.size());
    }
    s.styles = QFileInfo(d.filePath(kStylers)).isFile();
    s.contextMenu = QFileInfo(d.filePath(kContextMenu)).isFile();
    s.themes = themes(s).import;
    s.userLanguages = userLanguageFiles(s.dir).import;
    s.functionList = functionParsers(s).import;
    s.autoCompletion = apiFiles(s).import;
    return s;
}

std::vector<Source> detect(const QString& home, const QStringList& mountRoots)
{
    std::vector<Source> found;
    auto add = [&](const QString& dir, const QString& programDir, const QString& label) {
        if (!looksLikeConfig(dir))
            return;
        const QString clean = QDir::cleanPath(dir);
        if (std::any_of(found.begin(), found.end(), [&](const Source& s) { return s.dir == clean; }))
            return;
        Source s = scan(dir, programDir);
        if (s.isEmpty())
            return;
        s.label = label;
        found.push_back(std::move(s));
    };
    auto programIn = [](const QString& root) {
        for (const char* folder : {"Program Files/Notepad++", "Program Files (x86)/Notepad++"}) {
            const QString dir = QDir(root).filePath(QLatin1String(folder));
            if (QFileInfo(QDir(dir).filePath(QStringLiteral("autoCompletion"))).isDir())
                return QDir::cleanPath(dir);
        }
        return QString();
    };
    // Una unidad C: de Wine o una partición de Windows: cada usuario y su %APPDATA%
    auto scanDrive = [&](const QString& drive, const QString& usersFolder, const QString& label) {
        const QString program = programIn(drive);
        const QDir users(QDir(drive).filePath(usersFolder));
        for (const QString& user : users.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name)) {
            for (const char* appData : {"AppData/Roaming/Notepad++", "Application Data/Notepad++"})
                add(QDir(users.filePath(user)).filePath(QLatin1String(appData)), program, label);
        }
    };
    auto shortHome = [&](const QString& path) {
        const QString clean = QDir::cleanPath(path);
        const QString h = QDir::cleanPath(home);
        return clean.startsWith(h + QLatin1Char('/')) ? QStringLiteral("~") + clean.mid(h.size()) : clean;
    };
    auto wine = [&](const QString& prefix) {
        scanDrive(QDir(prefix).filePath(QStringLiteral("drive_c")), QStringLiteral("users"),
                  QCoreApplication::translate("NppImport", "Wine (%1)").arg(shortHome(prefix)));
    };

    // Prefijos de Wine
    QStringList prefixes{QDir(home).filePath(QStringLiteral(".wine"))};
    if (const QString env = qEnvironmentVariable("WINEPREFIX"); !env.isEmpty())
        prefixes.prepend(env);
    for (const char* parent : {".local/share/wineprefixes", ".local/share/bottles/bottles",
                               ".var/app/com.usebottles.bottles/data/bottles/bottles", ".PlayOnLinux/wineprefix"}) {
        const QDir dir(QDir(home).filePath(QLatin1String(parent)));
        for (const QString& name : dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name))
            prefixes << dir.filePath(name);
    }
    for (const QString& prefix : prefixes)
        wine(prefix);

    // Particiones de Windows montadas
    QStringList roots = mountRoots;
    if (roots.isEmpty()) {
        const QString user = qEnvironmentVariable("USER");
        roots << QStringLiteral("/media/") + user << QStringLiteral("/run/media/") + user << QStringLiteral("/mnt");
    }
    for (const QString& root : roots) {
        const QDir mounts(root);
        for (const QString& name : mounts.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name)) {
            const QString drive = mounts.filePath(name);
            if (QFileInfo(QDir(drive).filePath(QStringLiteral("Users"))).isDir())
                scanDrive(drive, QStringLiteral("Users"), QCoreApplication::translate("NppImport", "Windows (%1)").arg(QDir::cleanPath(drive)));
        }
    }
    return found;
}

Report run(const Source& source, const std::set<Item>& items, const QString& configDir)
{
    Report report;
    Backup backup(configDir);
    auto wanted = [&](Item item) { return items.count(item) && source.has(item); };

    if (wanted(Item::Shortcuts))
        importShortcuts(source, configDir, backup, report);
    if (wanted(Item::Styles))
        replaceFile(source, kStylers, "LexerStyles", QCoreApplication::translate("NppImport", "Styles (stylers.xml)"), configDir, backup, report);
    if (wanted(Item::ContextMenu))
        replaceFile(source, kContextMenu, "ScintillaContextMenu", QCoreApplication::translate("NppImport", "Context menu (contextMenu.xml)"), configDir, backup, report);
    if (items.count(Item::Themes)) {
        const Classified c = themes(source);
        copyFiles(QDir(source.dir).filePath(QStringLiteral("themes")), c.import, QStringLiteral("themes"), configDir, backup, report);
        if (!c.import.isEmpty())
            report.imported << QCoreApplication::translate("NppImport", "Themes: %1").arg(c.import.join(QStringLiteral(", ")).remove(QStringLiteral(".xml")));
        report.skipped << c.skipped;
    }
    if (items.count(Item::UserLanguages)) {
        importUserLanguages(source, configDir, report);
        report.skipped << userLanguageFiles(source.dir).skipped;
    }
    if (items.count(Item::FunctionList)) {
        const Classified c = functionParsers(source);
        copyFiles(QDir(source.dir).filePath(QStringLiteral("functionList")), c.import, QStringLiteral("functionList"), configDir,
                  backup, report);
        if (!c.import.isEmpty()) {
            mergeOverrideMap(source, c.import, configDir, backup, report);
            report.imported << QCoreApplication::translate("NppImport", "Function List parsers: %1").arg(c.import.join(QStringLiteral(", ")));
            report.needsRestart = true;
        }
        report.skipped << c.skipped;
    }
    if (items.count(Item::AutoCompletion)) {
        const Classified c = apiFiles(source);
        copyFiles(apiDir(source), c.import, QStringLiteral("autoCompletion"), configDir, backup, report);
        if (!c.import.isEmpty()) {
            report.imported << QCoreApplication::translate("NppImport", "Auto-completion files: %1").arg(c.import.join(QStringLiteral(", ")));
            report.needsRestart = true;
        }
        report.skipped << c.skipped;
    }
    report.backupDir = backup.dir();
    return report;
}

} // namespace edita::nppimport
