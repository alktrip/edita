// This file is part of Edita.
// Copyright (C) 2026 Edita contributors
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Página de inicio (no existe en N++).

#include "AppInfo.h"
#include "FakePrompter.h"
#include "core/IssueReport.h"
#include "ui/CommandPalette.h"
#include "ui/EditorPane.h"
#include "ui/EditorView.h"
#include "ui/Appearance.h"
#include "ui/MainWindow.h"
#include "ui/NppImport.h"
#include "ui/WelcomePage.h"

#include <QAction>
#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QLineEdit>
#include <QTemporaryDir>
#include <QTest>
#include <QUrlQuery>
#include <QToolButton>

using namespace edita;
using edita::test::FakePrompter;
using namespace std::string_literals;

namespace {

void writeFile(const QString& path, const QByteArray& data = "texto\n")
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(data);
}

} // namespace

class TestWelcome : public QObject
{
    Q_OBJECT

    QTemporaryDir _tmp;

    std::unique_ptr<MainWindow> window()
    {
        auto w = std::make_unique<MainWindow>();
        w->setPrompter(std::make_unique<FakePrompter>());
        QCoreApplication::processEvents();
        return w;
    }

private slots:
    void initTestCase()
    {
        QVERIFY(_tmp.isValid());
        qputenv("XDG_CONFIG_HOME", _tmp.filePath("config").toUtf8());
    }

    // Fase 62: la versión de la beta y Ayuda › Reportar un problema
    void versionAndReportAProblem()
    {
        // La versión que ve el usuario lleva la etapa; los plugins ven solo los números
        static const QRegularExpression format(QStringLiteral("^\\d+\\.\\d+\\.\\d+(-(alpha|beta|rc)\\.\\d+)?$"));
        QVERIFY2(format.match(QString::fromUtf8(kAppVersion)).hasMatch(), kAppVersion);
        QVERIFY(QString::fromUtf8(kAppVersion).startsWith(QString::fromUtf8(kAppVersionNumber)));
        QCOMPARE(QString::fromUtf8(kHomepageUrl), QStringLiteral("https://github.com/alktrip/edita"));

        issue_report::SystemInfo system;
        system.os = QStringLiteral("Ubuntu 24.04 LTS");
        system.kernel = QStringLiteral("6.8.0");
        system.architecture = QStringLiteral("x86_64");
        system.qtVersion = QStringLiteral("6.8.3");
        system.platform = QStringLiteral("wayland");
        system.desktop = QStringLiteral("KDE");
        system.appImage = true;
        QCOMPARE(issue_report::describe(system),
                 QStringLiteral("Ubuntu 24.04 LTS (x86_64, Linux 6.8.0), KDE, wayland, Qt 6.8.3, AppImage"));
        system.desktop.clear();
        system.appImage = false;
        QVERIFY(issue_report::describe(system).endsWith(QStringLiteral("wayland, Qt 6.8.3, not an AppImage")));

        // El formulario de GitHub, con la versión y el sistema en los campos con ese id
        auto w = window();
        const QUrl url = w->issueReportUrl();
        QCOMPARE(url.toString(QUrl::RemoveQuery), QStringLiteral("https://github.com/alktrip/edita/issues/new"));
        const QUrlQuery query(url);
        QCOMPARE(query.queryItemValue(QStringLiteral("template")), QStringLiteral("bug.yml"));
        QCOMPARE(query.queryItemValue(QStringLiteral("version")), QString::fromUtf8(kAppVersion));
        QVERIFY(query.queryItemValue(QStringLiteral("system"), QUrl::FullyDecoded).contains(QStringLiteral("Qt ")));
        // La plantilla existe y tiene esos campos
        QFile form(QStringLiteral(EDITA_SOURCE_DIR "/.github/ISSUE_TEMPLATE/bug.yml"));
        QVERIFY(form.open(QIODevice::ReadOnly));
        const QByteArray yaml = form.readAll();
        QVERIFY(yaml.contains("id: version"));
        QVERIFY(yaml.contains("id: system"));

        // La orden abre esa dirección; si no hay navegador, la muestra en un aviso
        QAction* report = w->findChild<QAction*>(QStringLiteral("actionReportProblem"));
        QVERIFY(report);
        QList<QUrl> opened;
        w->setUrlOpener([&opened](const QUrl& u) { opened << u; return true; });
        report->trigger();
        QCOMPARE(opened, QList<QUrl>{url});
        auto prompter = std::make_unique<FakePrompter>();
        FakePrompter* fake = prompter.get();
        w->setPrompter(std::move(prompter));
        w->setUrlOpener([](const QUrl&) { return false; });
        report->trigger();
        QCOMPARE(fake->warnings.size(), 1);
        QVERIFY(fake->warnings[0].contains(QStringLiteral("https://github.com/alktrip/edita/issues/new")));
    }

    void shownWhileTheOnlyDocumentIsNewAndEmpty()
    {
        auto w = window();
        QVERIFY(w->welcomePage());
        QVERIFY(w->isWelcomeVisible());
        // Escribir empieza a escribir en el documento nuevo
        QTest::keyClicks(w->welcomePage(), QStringLiteral("H"));
        QVERIFY(!w->isWelcomeVisible());
        QTest::keyClicks(w->editor(), QStringLiteral("ola"));
        QCOMPARE(w->documents().text(w->currentBuffer()), "Hola"s);
        // Al cerrar todo, N++ deja un «new» vacío: vuelve la página
        w->editor()->sends(SCI_SETTEXT, 0, "");
        w->editor()->sci(SCI_SETSAVEPOINT);
        QAction* closeAll = w->findChild<QAction*>(QStringLiteral("actionCloseAll"));
        QVERIFY(closeAll);
        closeAll->trigger();
        QTRY_VERIFY(w->isWelcomeVisible());
        // Abrir un archivo la quita
        const QString file = _tmp.filePath("files/nota.txt");
        writeFile(file);
        QVERIFY(w->openFile(file) != kInvalidBuffer);
        QTRY_VERIFY(!w->isWelcomeVisible());
        // Esc también (y Ayuda › Página de inicio la vuelve a mostrar)
        QAction* show = w->findChild<QAction*>(QStringLiteral("actionWelcomePage"));
        QVERIFY(show);
        show->trigger();
        QVERIFY(w->isWelcomeVisible());
        QTest::keyClick(w->welcomePage(), Qt::Key_Escape);
        QVERIFY(!w->isWelcomeVisible());
        QCOMPARE(QFileInfo(w->documents().buffer(w->currentBuffer())->filePath()).fileName(), QStringLiteral("nota.txt"));
    }

    void cardsAndRecentItems()
    {
        const QString file = _tmp.filePath("files/reciente.md");
        writeFile(file, "# Hola\n");
        const QString folder = _tmp.filePath("proyecto");
        QDir().mkpath(folder);
        {
            auto first = window();
            QVERIFY(first->openFile(file) != kInvalidBuffer);
            QVERIFY(first->addFolderToWorkspace(folder));
            // Pasa a recientes al cerrar su pestaña (como en N++)
            first->findChild<QAction*>(QStringLiteral("actionClose"))->trigger();
            first->close();
        }
        auto w = window();
        QTRY_VERIFY(w->isWelcomeVisible());
        WelcomePage* page = w->welcomePage();
        QVERIFY(page->recentFileTexts().contains(file));
        QCOMPARE(page->recentFolderTexts().value(0), QDir::cleanPath(folder));
        // Un reciente lo abre
        QVERIFY(page->clickRecent(file));
        QTRY_VERIFY(!w->isWelcomeVisible());
        QCOMPARE(w->documents().buffer(w->currentBuffer())->filePath(), file);

        // «Nuevo archivo»: se queda en el documento vacío (sin crear otro)
        auto other = window();
        QVERIFY(other->isWelcomeVisible());
        QVERIFY(other->welcomePage()->clickCard(QStringLiteral("welcomeNewFile")));
        QVERIFY(!other->isWelcomeVisible());
        QCOMPARE(other->findChild<EditorPane*>(QStringLiteral("mainPane"))->count(), 1);
        // «Paleta de órdenes» la abre
        other->showWelcomePage();
        QVERIFY(other->welcomePage()->clickCard(QStringLiteral("welcomePalette")));
        QVERIFY(other->commandPalette() && !other->commandPalette()->isHidden());
        QCOMPARE(other->commandPalette()->input()->text(), QStringLiteral(">"));
    }

    void clickingARecentFileWithTheMouse()
    {
        // Abrir un archivo lo quita de recientes y la página se vuelve a llenar: la fila en
        // la que se hizo clic no se puede borrar mientras atiende el clic (se cerraba Edita)
        const QString file = _tmp.filePath("files/clic.txt");
        writeFile(file);
        {
            auto first = window();
            QVERIFY(first->openFile(file) != kInvalidBuffer);
            first->findChild<QAction*>(QStringLiteral("actionClose"))->trigger();
            first->close();
        }
        auto w = window();
        w->show();
        QVERIFY(QTest::qWaitForWindowExposed(w.get()));
        QTRY_VERIFY(w->isWelcomeVisible());
        QFrame* row = nullptr;
        for (QFrame* frame : w->welcomePage()->findChildren<QFrame*>()) {
            if (frame->property("path").toString() == file)
                row = frame;
        }
        QVERIFY(row);
        QTest::mouseClick(row, Qt::LeftButton);
        QTRY_VERIFY(!w->isWelcomeVisible());
        QCOMPARE(w->documents().buffer(w->currentBuffer())->filePath(), file);
        QCoreApplication::processEvents(); // lo que quedó por borrar
    }

    void openingAFileHidesThePageEvenIfForced()
    {
        // Con la página abierta desde Ayuda (o tras tocar «Mostrar al iniciar») se quedaba
        // encima aunque se abriera un archivo reciente; y ese archivo salía de la lista
        const QString file = _tmp.filePath("files/forzada.txt");
        writeFile(file);
        {
            auto first = window();
            QVERIFY(first->openFile(file) != kInvalidBuffer);
            first->findChild<QAction*>(QStringLiteral("actionClose"))->trigger();
            first->close();
        }
        for (int variant = 0; variant < 2; ++variant) {
            auto w = window();
            w->show();
            QVERIFY(QTest::qWaitForWindowExposed(w.get()));
            QTRY_VERIFY(w->isWelcomeVisible());
            if (variant == 0) {
                w->showWelcomePage(); // Ayuda › Página de inicio
            } else {
                auto* box = w->welcomePage()->findChild<QCheckBox*>();
                QVERIFY(box);
                box->click(); // «Mostrar al iniciar» (dos veces: queda como estaba)
                box->click();
            }
            QFrame* row = nullptr;
            for (QFrame* frame : w->welcomePage()->findChildren<QFrame*>()) {
                if (frame->property("path").toString() == file)
                    row = frame;
            }
            QVERIFY2(row, qPrintable(QString::number(variant)));
            QTest::mouseClick(row, Qt::LeftButton);
            QTRY_VERIFY2(!w->isWelcomeVisible(), qPrintable(QString::number(variant)));
            QCOMPARE(w->documents().buffer(w->currentBuffer())->filePath(), file);
            w->findChild<QAction*>(QStringLiteral("actionClose"))->trigger();
            QCoreApplication::processEvents();
        }
    }

    void switchingToDarkRestylesThePage()
    {
        // La hoja de estilo de la página no recibe PaletteChange al cambiar de modo: se
        // vuelve a pintar con los colores del modo nuevo
        auto w = window();
        Preferences p = w->preferences();
        p.darkModeFollowSystem = false;
        p.darkModeEnabled = false;
        w->setPreferences(p);
        QTRY_VERIFY(w->isWelcomeVisible());
        WelcomePage* page = w->welcomePage();
        const QString light = page->styleSheet();
        page->findChild<QToolButton*>(QStringLiteral("welcomeModeDark"))->click();
        QVERIFY(page->styleSheet() != light);
        QVERIFY(page->styleSheet().contains(appearance::accent(true).name()));
        page->findChild<QToolButton*>(QStringLiteral("welcomeModeLight"))->click();
        QCOMPARE(page->styleSheet(), light);
    }

    void appearanceFromThePage()
    {
        auto w = window();
        QVERIFY(w->isWelcomeVisible());
        WelcomePage* page = w->welcomePage();
        // Oscuro, claro o el del sistema
        page->findChild<QToolButton*>(QStringLiteral("welcomeModeDark"))->click();
        QVERIFY(w->preferences().darkModeEnabled);
        QVERIFY(!w->preferences().darkModeFollowSystem);
        page->findChild<QToolButton*>(QStringLiteral("welcomeModeSystem"))->click();
        QVERIFY(w->preferences().darkModeFollowSystem);
        page->findChild<QToolButton*>(QStringLiteral("welcomeModeLight"))->click();
        QVERIFY(!w->preferences().darkModeEnabled);
        // El tema
        auto* themes = page->findChild<QComboBox*>(QStringLiteral("welcomeTheme"));
        QVERIFY(themes);
        const int dracula = themes->findText(QStringLiteral("Dracula"));
        QVERIFY(dracula > 0);
        themes->setCurrentIndex(dracula);
        emit themes->activated(dracula);
        QCOMPARE(w->preferences().lightThemeName, QStringLiteral("Dracula.xml"));
        // No mostrarla al iniciar
        page->findChild<QCheckBox*>(QStringLiteral("welcomeShowOnStartup"))->setChecked(false);
        QVERIFY(!w->preferences().showWelcome);
        auto again = window();
        QVERIFY(!again->isWelcomeVisible());
        Preferences p = again->preferences();
        p.showWelcome = true;
        p.lightThemeName.clear();
        again->setPreferences(p);
        QTRY_VERIFY(again->isWelcomeVisible());
    }

    // Fase 121: «¿Vienes de Notepad++?» abre el asistente; desaparece después de importar algo
    void importFromNotepadPlusPlusLink()
    {
        auto w = std::make_unique<MainWindow>();
        auto owned = std::make_unique<FakePrompter>();
        FakePrompter* prompter = owned.get();
        w->setPrompter(std::move(owned));
        QCoreApplication::processEvents();
        QTRY_VERIFY(w->isWelcomeVisible());
        WelcomePage* page = w->welcomePage();
        auto* link = page->findChild<QWidget*>(QStringLiteral("welcomeImportNpp"));
        QVERIFY(link);
        QVERIFY(!link->isHidden());
        int runs = 0;
        w->setNppImportRunner([&](std::vector<nppimport::Source>) { ++runs; });
        QVERIFY(page->clickCard(QStringLiteral("welcomeImportNpp")));
        QCOMPARE(runs, 1);

        prompter->confirmations.enqueue(false); // no reiniciar
        const nppimport::Source source =
            nppimport::scan(QStringLiteral(EDITA_FIXTURES_DIR "/nppimport/AppData/Roaming/Notepad++"));
        QVERIFY(!w->importFromNpp(source, {nppimport::Item::Themes}).imported.isEmpty());
        QVERIFY(link->isHidden());
        w->close();
        auto next = window(); // y no vuelve
        QVERIFY(next->welcomePage()->findChild<QWidget*>(QStringLiteral("welcomeImportNpp"))->isHidden());
    }
};

QTEST_MAIN(TestWelcome)
#include "tst_welcome.moc"
