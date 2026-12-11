// This file is part of Edita.
// Copyright (C) 2026 Edita contributors
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Fase 117: pruebas de robustez («fuzzing» por mutación). Cada lector de lo que llega de fuera
// (archivos de texto, configuración de Notepad++, sesiones, API, temas, lenguajes del usuario,
// snippets, el catálogo de plugins y su firma, CSV, JSON, YAML, diferencias) recibe miles de
// variantes dañadas de un archivo válido: bytes cambiados, cortes, trozos repetidos, números
// enormes, etiquetas sin cerrar. Nada puede colgar ni romper Edita, y donde hay una regla que
// comprobar (una firma alterada no vale; los cambios de un diff caen dentro del texto), se
// comprueba. En la CI corre también con AddressSanitizer y UndefinedBehaviorSanitizer.
//
// Las semillas son fijas: un fallo se repite igual. EDITA_FUZZ_ITERATIONS cambia cuántas
// variantes prueba cada lector (por omisión, 300) y EDITA_FUZZ_SEED, la semilla.

#include "core/ApiFile.h"
#include "core/ContextMenuXml.h"
#include "core/CsvTable.h"
#include "core/LineDiff.h"
#include "core/Macro.h"
#include "core/Minisign.h"
#include "core/PluginCatalog.h"
#include "core/Session.h"
#include "core/Snippet.h"
#include "core/StructuredData.h"
#include "core/TextFile.h"
#include "core/TodoScan.h"
#include "core/UserCommands.h"
#include "syntax/LanguageRegistry.h"
#include "syntax/StyleSheet.h"
#include "syntax/UserLanguages.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

#include <array>
#include <cstdint>
#include <functional>
#include <random>
#include <string>

using namespace edita;

namespace {

int iterations()
{
    bool ok = false;
    const int n = qEnvironmentVariableIntValue("EDITA_FUZZ_ITERATIONS", &ok);
    return ok && n > 0 ? n : 300;
}

std::uint32_t baseSeed()
{
    bool ok = false;
    const int n = qEnvironmentVariableIntValue("EDITA_FUZZ_SEED", &ok);
    return ok ? static_cast<std::uint32_t>(n) : 20261207u;
}

QByteArray readAll(const QString& path)
{
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

bool writeAll(const QString& path, const QByteArray& data)
{
    QFile f(path);
    return f.open(QIODevice::WriteOnly | QIODevice::Truncate) && f.write(data) == data.size();
}

// Lo que más daño hace a un lector: números enormes o negativos, entidades y etiquetas a
// medias, bytes de BOM y de UTF-8 inválido, NUL
const std::array<QByteArray, 18> kTokens = {
    QByteArray("99999999999999999999"), QByteArray("-2147483649"), QByteArray("-1"), QByteArray("0x7fffffff"),
    QByteArray("&#x0;"), QByteArray("&#xFFFFFF;"), QByteArray("&amp"), QByteArray("<"), QByteArray("</"),
    QByteArray("<!--"), QByteArray("<![CDATA["), QByteArray("\"\""), QByteArray("\xef\xbb\xbf"),
    QByteArray("\xff\xfe"), QByteArray("\xc3\x28"), QByteArray("\xf4\x90\x80\x80"), QByteArray("\0", 1),
    QByteArray("{\"a\":[[[[[[[[[[")};

class Mutator
{
public:
    explicit Mutator(std::uint32_t seed)
        : _rng(seed)
    {
    }

    int below(int n) { return n <= 0 ? 0 : static_cast<int>(_rng() % static_cast<std::uint32_t>(n)); }

    QByteArray mutate(QByteArray data)
    {
        const int rounds = 1 + below(6);
        for (int r = 0; r < rounds; ++r) {
            const int size = static_cast<int>(data.size());
            const int at = below(size + 1);
            switch (below(8)) {
            case 0: // un byte cualquiera
                if (size)
                    data[at % size] = static_cast<char>(_rng());
                break;
            case 1: // bytes al azar
                data.insert(at, randomBytes(1 + below(16)));
                break;
            case 2: // cortar
                data.truncate(at);
                break;
            case 3: // quitar un trozo
                data.remove(at, 1 + below(64));
                break;
            case 4: { // repetir un trozo (anidamientos, listas largas)
                const QByteArray piece = data.mid(at, 1 + below(256));
                for (int i = below(8); i >= 0; --i)
                    data.insert(at, piece);
                break;
            }
            case 5: // algo que suele romper lectores
                data.insert(at, kTokens[static_cast<std::size_t>(below(static_cast<int>(kTokens.size())))]);
                break;
            case 6: { // un número del texto, cambiado por uno extremo
                const int digit = static_cast<int>(data.indexOf(QByteArray::number(below(10)), at));
                if (digit >= 0)
                    data.insert(digit, kTokens[static_cast<std::size_t>(below(4))]);
                break;
            }
            default: // cambiar dos trozos de sitio
                if (size > 2) {
                    const int other = below(size);
                    const QByteArray a = data.mid(at, 32), b = data.mid(other, 32);
                    data.replace(std::min(at, size - 1), static_cast<int>(a.size()), b);
                }
                break;
            }
        }
        return data;
    }

    QByteArray randomBytes(int n)
    {
        QByteArray out(n, '\0');
        for (char& c : out)
            c = static_cast<char>(_rng());
        return out;
    }

private:
    std::mt19937 _rng;
};

} // namespace

class TestRobustness : public QObject
{
    Q_OBJECT

    QTemporaryDir _tmp;

    // Cada variante de `seed` se escribe en un archivo y se le pasa a `read`
    void fuzzFile(const char* what, const QByteArray& seed, const QString& fileName,
                  const std::function<void(const QString&, const QByteArray&)>& read)
    {
        QVERIFY2(!seed.isEmpty(), what);
        const QString path = _tmp.filePath(fileName);
        Mutator mutator(baseSeed() ^ static_cast<std::uint32_t>(qHash(QByteArray(what))));
        QVERIFY(writeAll(path, seed));
        read(path, seed); // la semilla, tal cual
        if (QTest::currentTestFailed())
            return;
        for (int i = 0; i < iterations(); ++i) {
            const QByteArray data = mutator.mutate(seed);
            QVERIFY(writeAll(path, data));
            markCurrent(fileName, data);
            read(path, data);
            if (QTest::currentTestFailed()) {
                saveFailure(fileName, data);
                qWarning("%s: variante %d", what, i);
                return;
            }
        }
        clearCurrent(fileName);
    }

    void fuzzText(const char* what, const QByteArray& seed, const std::function<void(const QByteArray&)>& read)
    {
        Mutator mutator(baseSeed() ^ static_cast<std::uint32_t>(qHash(QByteArray(what))));
        read(seed);
        for (int i = 0; i < iterations(); ++i) {
            const QByteArray data = mutator.mutate(seed);
            markCurrent(QString::fromLatin1(what), data);
            read(data);
            if (QTest::currentTestFailed()) {
                saveFailure(QString::fromLatin1(what), data);
                qWarning("%s: variante %d", what, i);
                return;
            }
        }
        clearCurrent(QString::fromLatin1(what));
    }

    // Con EDITA_FUZZ_OUTPUT, la variante que se está probando queda en <nombre>.current antes de
    // leerla: si un sanitizer detiene el proceso, ese archivo es el culpable
    static QString currentFile(const QString& name)
    {
        const QString out = qEnvironmentVariable("EDITA_FUZZ_OUTPUT");
        if (out.isEmpty() || !QDir().mkpath(out))
            return {};
        return QDir(out).filePath(name + QStringLiteral(".current"));
    }
    static void markCurrent(const QString& name, const QByteArray& data)
    {
        if (const QString file = currentFile(name); !file.isEmpty())
            writeAll(file, data);
    }
    static void clearCurrent(const QString& name)
    {
        if (const QString file = currentFile(name); !file.isEmpty())
            QFile::remove(file);
    }

    // La variante que hizo fallar a un lector: junto a la prueba y, si EDITA_FUZZ_OUTPUT nombra una
    // carpeta (el fuzzing nocturno de la CI), también ahí, para adjuntarla al issue
    void saveFailure(const QString& name, const QByteArray& data)
    {
        const QString file = name + QStringLiteral(".failed");
        writeAll(_tmp.filePath(file), data);
        const QString out = qEnvironmentVariable("EDITA_FUZZ_OUTPUT");
        if (!out.isEmpty() && QDir().mkpath(out))
            writeAll(QDir(out).filePath(file), data);
    }

    static QByteArray source(const char* relative) { return readAll(QStringLiteral(EDITA_SOURCE_DIR "/") + QLatin1String(relative)); }

private slots:
    void initTestCase()
    {
        QVERIFY(_tmp.isValid());
        qputenv("XDG_CONFIG_HOME", _tmp.filePath("config").toUtf8());
        qInfo("EDITA_FUZZ_ITERATIONS=%d EDITA_FUZZ_SEED=%u", iterations(), baseSeed());
    }

    // Archivos de texto: la detección de codificación y de fin de línea, por bloques pequeños
    // para que una secuencia multibyte quede partida entre dos
    void textFiles()
    {
        const QDir fixtures(QStringLiteral(EDITA_FIXTURES_DIR "/encoding"));
        for (const QString& name : fixtures.entryList(QDir::Files)) {
            const QByteArray seed = readAll(fixtures.filePath(name));
            if (seed.isEmpty())
                continue;
            fuzzFile(qPrintable(QStringLiteral("texto ") + name), seed, QStringLiteral("texto.txt"),
                     [](const QString& path, const QByteArray& data) {
                         for (const std::size_t block : {std::size_t{7}, kLoadBlockSize}) {
                             LoadOptions options;
                             options.blockSize = block;
                             std::string utf8;
                             const LoadResult result = loadTextFile(path, options, utf8);
                             QVERIFY(result.ok());
                             QCOMPARE(result.fileSize, std::int64_t{data.size()});
                         }
                     });
        }
    }

    void sessions()
    {
        const QByteArray seed = readAll(QStringLiteral(EDITA_FIXTURES_DIR "/robustness/session.xml"));
        fuzzFile("session.xml", seed, QStringLiteral("session.xml"), [](const QString& path, const QByteArray&) {
            Session session;
            readSessionFile(path, session);
            for (const auto* view : {&session.mainView, &session.subView})
                for (const SessionFile& file : *view)
                    QVERIFY(file.tabColor >= -1 && file.tabColor <= 4);
        });
    }

    void macrosAndUserCommands()
    {
        const QByteArray seed = readAll(QStringLiteral(EDITA_FIXTURES_DIR "/macros/shortcuts.xml"));
        fuzzFile("shortcuts.xml", seed, QStringLiteral("shortcuts.xml"), [](const QString& path, const QByteArray&) {
            std::vector<SavedMacro> macros;
            readMacros(path, macros);
            std::vector<UserCommand> commands;
            readUserCommands(path, commands);
        });
    }

    void contextMenus()
    {
        fuzzFile("contextMenu.xml", source("data/contextMenu.xml"), QStringLiteral("contextMenu.xml"),
                 [](const QString& path, const QByteArray&) {
                     readContextMenu(path, nullptr, ContextMenuKind::Editor);
                     readContextMenu(path, nullptr, ContextMenuKind::Tab);
                 });
    }

    void apiFiles()
    {
        fuzzFile("API python.xml", source("data/autoCompletion/python.xml"), QStringLiteral("api.xml"),
                 [](const QString& path, const QByteArray&) {
                     ApiLanguage api;
                     loadApiFile(path, api);
                     for (const ApiKeyword& keyword : api.keywords)
                         QVERIFY(!keyword.name.empty());
                 });
    }

    // Temas y el modelo de lenguajes: un trozo de cada uno (enteros pesan cientos de KB)
    void themesAndLanguages()
    {
        const QByteArray theme = source("data/themes/Monokai.xml");
        fuzzText("tema", theme, [](const QByteArray& data) {
            StyleSheet sheet;
            sheet.loadFromString(std::string_view(data.constData(), static_cast<std::size_t>(data.size())));
        });
        QByteArray langs = source("data/langs.model.xml");
        const qsizetype cut = langs.indexOf("</Language>", 60000);
        QVERIFY(cut > 0);
        langs = langs.left(cut + 11) + "\n    </Languages>\n</NotepadPlus>\n";
        fuzzText("langs.xml", langs, [](const QByteArray& data) {
            LanguageRegistry registry;
            registry.loadFromString(std::string_view(data.constData(), static_cast<std::size_t>(data.size())));
        });
    }

    void userDefinedLanguages()
    {
        const QString config = _tmp.filePath("udl");
        QDir().mkpath(config + QStringLiteral("/userDefineLangs"));
        fuzzFile("UDL", source("data/userDefineLangs/markdown._preinstalled.udl.xml"),
                 QStringLiteral("udl/userDefineLangs/md.xml"), [&](const QString&, const QByteArray&) {
                     UserLanguages languages;
                     languages.load(config);
                 });
    }

    void snippets()
    {
        fuzzFile("snippets", source("data/snippets/cpp.json"), QStringLiteral("snippets.json"),
                 [](const QString& path, const QByteArray&) {
                     const std::vector<snippet::Definition> defs = snippet::loadFile(path);
                     for (const snippet::Definition& def : defs)
                         snippet::parse(def.body);
                 });
        fuzzText("cuerpo de snippet", "for (${1:int} ${2:i} = 0; $2 < ${3:n}; ++$2) {\n\t$0${TM_SELECTED_TEXT}\n}",
                 [](const QByteArray& data) { snippet::parse(QString::fromUtf8(data)); });
    }

    // El catálogo de plugins llega de internet: su JSON y su firma
    void pluginCatalogAndSignature()
    {
        const QByteArray json = readAll(QStringLiteral(EDITA_FIXTURES_DIR "/catalog/plugins.json"));
        fuzzText("catálogo", json, [](const QByteArray& data) {
            PluginCatalog catalog;
            PluginCatalog::parse(data, catalog);
        });

        // Una firma alterada nunca vale, ni para otro contenido
        const QByteArray keyId = QByteArray::fromHex("0102030405060708");
        const QByteArray seed(32, '\x2a');
        minisign::PublicKey key;
        QVERIFY(minisign::parsePublicKey(minisign::publicKeyFromSeed(keyId, seed), key));
        const QByteArray signature = minisign::sign(json, keyId, seed, QStringLiteral("timestamp:1"));
        QVERIFY(minisign::verify(json, signature, key));
        Mutator mutator(baseSeed());
        for (int i = 0; i < iterations(); ++i) {
            const QByteArray data = mutator.mutate(json);
            if (data != json)
                QVERIFY2(!minisign::verify(data, signature, key), "un contenido alterado pasó la firma");
            // Una firma alterada puede pasar solo si lo firmado es lo mismo: el comentario no
            // firmado (la primera línea) o los espacios alrededor del base64 pueden cambiar; las
            // firmas y el comentario de confianza, no
            const QByteArray sig = mutator.mutate(signature);
            QString trusted;
            if (minisign::verify(json, sig, key, &trusted)) {
                const QList<QByteArray> a = sig.split('\n'), b = signature.split('\n');
                const bool same = trusted == QStringLiteral("timestamp:1")
                    && QByteArray::fromBase64(a.value(1).trimmed()) == QByteArray::fromBase64(b.value(1).trimmed())
                    && QByteArray::fromBase64(a.value(3).trimmed()) == QByteArray::fromBase64(b.value(3).trimmed());
                QVERIFY2(same, qPrintable(QStringLiteral("una firma alterada pasó:\n") + QString::fromLatin1(sig.toPercentEncoding(" :\n"))));
            }
            minisign::PublicKey other;
            minisign::parsePublicKey(QString::fromUtf8(mutator.mutate(minisign::publicKeyFromSeed(keyId, seed).toUtf8())), other);
        }
    }

    void structuredData()
    {
        const QByteArray json = readAll(QStringLiteral(EDITA_FIXTURES_DIR "/robustness/data.json"));
        fuzzText("JSON", json, [](const QByteArray& data) {
            const auto node = data::parseJson(QString::fromUtf8(data));
            if (node) {
                const QString formatted = data::formatJson(*node, 2);
                QVERIFY(data::parseJson(formatted).has_value());
                data::toYaml(*node);
                data::pathAt(*node, data.size() / 2);
            }
        });
        const QByteArray yaml = "name: Edita\nversion: [1, 0, 0]\nplugins:\n  - xml\n  - hex: {on: yes}\nblock: |\n  line one\n"
                                "  line two\nanchors:\n  base: &b {x: 1}\n  copy: *b\n'quoted key': \"v\\u00e9\"\n";
        fuzzText("YAML", yaml, [](const QByteArray& data) {
            const auto node = data::parseYaml(QString::fromUtf8(data));
            if (node)
                data::formatJson(*node, 4, true);
        });
    }

    void csv()
    {
        const QByteArray seed = "id,name,amount,note\n1,\"Smith, John\",10.5,\"said \"\"hi\"\"\"\n2,Ana,-3,\n3,\"multi\nline\",7,x\r\n";
        fuzzText("CSV", seed, [](const QByteArray& data) {
            const QString text = QString::fromUtf8(data);
            const QChar delimiter = csv::detectDelimiter(text);
            const auto records = csv::parse(text, delimiter);
            csv::hasHeader(records);
            csv::align(text, delimiter);
            csv::shrink(text, delimiter);
            const QStringList lines = text.split(QLatin1Char('\n'));
            for (const QString& line : lines)
                csv::columnAt(line, delimiter, line.size() / 2);
        });
    }

    // Las diferencias: cada cambio cae dentro de los dos textos
    void lineDiff()
    {
        const QByteArray base = source("src/core/LineDiff.cpp");
        Mutator mutator(baseSeed());
        for (int i = 0; i < iterations(); ++i) {
            const QByteArray a = mutator.mutate(base), b = mutator.mutate(base);
            const std::string_view va(a.constData(), static_cast<std::size_t>(a.size()));
            const std::string_view vb(b.constData(), static_cast<std::size_t>(b.size()));
            const auto oldLines = splitLines(va), newLines = splitLines(vb);
            bool complete = true;
            const auto changes = diffLines(oldLines, newLines, 200, &complete);
            for (const LineChange& c : changes) {
                QVERIFY(c.line >= 0 && c.count >= 0 && c.oldLine >= 0 && c.oldCount >= 0);
                QVERIFY(static_cast<std::size_t>(c.line + c.count) <= newLines.size());
                QVERIFY(static_cast<std::size_t>(c.oldLine + c.oldCount) <= oldLines.size());
            }
        }
    }

    void todoScan()
    {
        fuzzText("TODO", "// TODO: one\n# FIXME(ana) two\n/* HACK */ x; // XXX\nNOTE: BUG: nested TODO TODO\n",
                 [](const QByteArray& data) { todo::scanText(QString::fromUtf8(data), QStringLiteral("a.cpp")); });
    }
};

QTEST_GUILESS_MAIN(TestRobustness)
#include "tst_robustness.moc"
