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

#include "AppInfo.h"
#include "core/Sandbox.h"
#include "core/ConfigXml.h"
#include "core/CrashReport.h"
#include "core/Locale.h"
#include "core/CommandLine.h"
#include "core/FileAssociation.h"
#include "core/Paths.h"
#include "core/Preferences.h"
#include "syntax/DesktopFonts.h"
#include "ui/MainWindow.h"
#include "ui/RecipeCommands.h"
#include "ui/SingleInstance.h"
#include "ui/Translations.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QFileInfo>
#include <QFileOpenEvent>
#include <QTimer>

#include <functional>

namespace {

// macOS: Finder y el Dock no pasan los archivos por la línea de órdenes sino con
// QFileOpenEvent (también antes de que exista la ventana: se guardan hasta entonces)
class FileOpenFilter : public QObject
{
public:
    QStringList pending;
    std::function<void(const QString&)> open;

protected:
    bool eventFilter(QObject* watched, QEvent* event) override
    {
        if (event->type() != QEvent::FileOpen)
            return QObject::eventFilter(watched, event);
        const QString file = static_cast<QFileOpenEvent*>(event)->file();
        if (open)
            open(file);
        else
            pending << file;
        return true;
    }
};

} // namespace

int main(int argc, char* argv[])
{
    // Las fuentes de KDE guardadas por un Qt más nuevo (el AppImage trae Qt 6.8): sin
    // avisos, y con la fuente del escritorio aunque Qt no la entienda
    edita::desktopfonts::installWarningFilter();
    // Las órdenes de las recetas (ui/RecipeCommands.h) no necesitan pantalla: la CI no la tiene
    bool recipeCommand = false;
    for (int i = 1; i < argc; ++i) {
        const QByteArray arg(argv[i]);
        recipeCommand = recipeCommand || arg == "--build-recipe" || arg == "--check-plugin";
    }
    if (recipeCommand && qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM"))
        qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    FileOpenFilter fileOpen;
    app.installEventFilter(&fileOpen);
    edita::desktopfonts::apply();
    edita::initGlobalLocale(); // antes de cualquier regex: ver core/Locale.h
    QApplication::setApplicationName(QString::fromUtf8(edita::kAppId));
    QApplication::setApplicationDisplayName(QString::fromUtf8(edita::kAppName));
    QApplication::setApplicationVersion(QString::fromUtf8(edita::kAppVersion));
    // Si Edita falla, deja el reporte para ofrecerlo al volver a abrirlo
    edita::crash_report::install(edita::crash_report::defaultDirectory(), QString::fromUtf8(edita::kAppVersion));
    QApplication::setWindowIcon(edita::MainWindow::applicationIcon());
    QGuiApplication::setDesktopFileName(QString::fromUtf8(edita::kDesktopId)); // Wayland: une la ventana con su .desktop
    edita::paths::useOwnQtSettings(); // el diálogo de archivos de Qt, sin compartir QtProject.conf
    if (recipeCommand) {
        QTextStream out(stdout);
        return edita::runRecipeCommandLine(QCoreApplication::arguments(), out);
    }
    // El idioma antes de crear cualquier texto: el de config.xml o el del sistema
    edita::Preferences prefs;
    {
        edita::ConfigXml config;
        config.load(edita::paths::configDir() + QStringLiteral("/config.xml"));
        prefs = edita::loadPreferences(config);
        edita::i18n::installFromPreference(prefs.language);
        QCoreApplication::setAttribute(Qt::AA_DontUseNativeDialogs, prefs.qtFileDialog);
    }

    QCommandLineParser parser;
    const edita::CommandLineOptions options = edita::setupCommandLine(parser);
    parser.process(app);

    // Rutas completas: la instancia que las recibe puede estar en otra carpeta
    edita::InstanceRequest request;
    for (const QString& file : parser.positionalArguments())
        request.files << QFileInfo(file).absoluteFilePath();
    if (parser.isSet(options.line))
        request.line = parser.value(options.line).toInt();
    if (parser.isSet(options.column))
        request.column = parser.value(options.column).toInt();
    if (parser.isSet(options.language))
        request.language = parser.value(options.language);
    if (parser.isSet(options.session))
        request.session = QFileInfo(parser.value(options.session)).absoluteFilePath();

    // winmain.cpp de N++: con una sola instancia (lo normal), si ya hay una abierta se
    // le pasan los archivos y esta termina
    const QString socket = edita::InstanceServer::socketName(edita::paths::baseConfigDir());
    const bool multiInst = parser.isSet(options.multiInst) || prefs.multiInstSetting == edita::MultiInst::Always;
    if (!multiInst && edita::InstanceServer::send(socket, request))
        return 0;
    // Con varias instancias, solo la primera recuerda la sesión
    const bool firstInstance = !edita::InstanceServer::isRunning(socket);
    // Flatpak (fase 105): los programas del sistema (git, servidores de lenguaje, la shell…)
    // se lanzan fuera de la sandbox
    edita::sandbox::setup();
    // Preferencias › Asociación de archivos: si el edita.desktop que escribió un AppImage
    // apunta a uno que ya no está (otra versión, otra carpeta), pasa a este (en Flatpak, las
    // asociaciones son las de su .desktop)
    if (!edita::sandbox::isStorePackage())
        edita::file_association::FileAssociations().refreshLauncher();

    edita::MainWindow window;
    window.restoreWindowGeometry();
    window.show();
    // Como N++: primero la sesión anterior y después los archivos de la línea de comandos
    window.setSessionEnabled(!parser.isSet(options.noSession) && firstInstance);
    window.restoreLastSession();
    request.files << fileOpen.pending;
    window.openFromOtherInstance(request, /*raise*/ false);
    fileOpen.open = [&window](const QString& file) {
        edita::InstanceRequest r;
        r.files << file;
        window.openFromOtherInstance(r, /*raise*/ true);
    };
    window.notifyPluginsReady(); // NPPN_READY: todo listo
    // ¿Vienes de Notepad++? Si su configuración está en Wine o en Windows, se ofrece una vez
    if (firstInstance)
        QTimer::singleShot(0, &window, [&window] { window.offerNppImport(QDir::homePath()); });

    edita::InstanceServer server;
    if (firstInstance && server.listen(socket))
        QObject::connect(&server, &edita::InstanceServer::requestReceived, &window,
                         [&window](const edita::InstanceRequest& r) { window.openFromOtherInstance(r, /*raise*/ true); });
    return QApplication::exec();
}
