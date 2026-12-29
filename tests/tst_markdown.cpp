#include "MarkdownFiles.h"
#include "storage/EntryStore.h"
#include <QtTest>

class MarkdownTests : public QObject
{
    Q_OBJECT

private slots:
    void notebookImages()
    {
        QTemporaryDir temp;
        QDir root(temp.path());
        QVERIFY(root.mkpath("book/entries"));
        QVERIFY(root.mkpath("book/attachments"));
        const auto base = QUrl::fromLocalFile(root.filePath("book/entries/"));
        const auto file = root.filePath("book/attachments/a photo.png");
        QVERIFY(QFile(file).open(QIODevice::WriteOnly));
        const auto outside = root.filePath("outside.png");
        QVERIFY(QFile(outside).open(QIODevice::WriteOnly));
        QVERIFY(QFile::link(outside, root.filePath("book/attachments/link.png")));
        MarkdownFiles files;
        QCOMPARE(files.notebookImage(base, QUrl("../attachments/a%20photo.png")),
                 QUrl::fromLocalFile(file));
        for (const auto &path : {"../attachments/missing.png", "../attachments/link.png",
                                 "../../outside.png", "https://example.org/image.png",
                                 "//example.org/image.png", "file:///etc/passwd"})
            QVERIFY(files.notebookImage(base, QUrl(path)).isEmpty());
    }

    void roundTrip_data()
    {
        QTest::addColumn<QByteArray>("source");
        QTest::newRow("empty") << QByteArray();
        QTest::newRow("unicode") << QByteArray("# Café 🪴\n\nनमस्ते\n\n**bold** and *italics*");
        QTest::newRow("whitespace") << QByteArray("Hard break  \nnext\n\n\tcode\n\n\n");
        QTest::newRow("windows") << QByteArray("line one\r\nline two\r\n");
        QTest::newRow("bom") << QByteArray("\xef\xbb\xbf# heading\n");
        QTest::newRow("markdown") << QByteArray(
            "# Notes\n\n---\ncategory: [a, b]\n---\n\n![Image](../attachments/photo.png)\n"
            "\n> quote\n\n```yaml\n---\ntitle: test\n```\n");
    }

    void roundTrip()
    {
        QFETCH(QByteArray, source);
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        QFile input(temp.filePath("input.md"));
        QVERIFY(input.open(QIODevice::WriteOnly));
        QCOMPARE(input.write(source), source.size());
        input.close();

        MarkdownFiles files;
        EntryDocument doc;
        bool generated = false;
        QCOMPARE(EntryStore::load(input.fileName(), doc, &generated), QString());
        QVERIFY(generated);
        QCOMPARE(doc.markdown().toUtf8(), source);
        doc.entry.title = "Quotes: \"hello\" # [] 🪴";
        QCOMPARE(EntryStore::save(temp.path(), doc, true), QString());
        EntryDocument loaded;
        const auto path = temp.filePath(doc.entry.fileName);
        QCOMPARE(EntryStore::load(path, loaded), QString());
        QCOMPARE(loaded.entry.title, doc.entry.title);
        QCOMPARE(loaded.text, doc.text);

        QFile output(temp.filePath("export.markdown"));
        QCOMPARE(files.write(QUrl::fromLocalFile(output.fileName()), loaded.markdown()), QString());
        QVERIFY(output.open(QIODevice::ReadOnly));
        QCOMPARE(output.readAll(), source);
        const auto saved = loaded.original;
        QCOMPARE(EntryStore::save(temp.path(), loaded), QString());
        QCOMPARE(loaded.original, saved);
    }

    void preserveOriginal()
    {
        QTemporaryDir temp;
        const QByteArray bytes = "\xef\xbb\xbf---\r\n"
            "id: 5016b384-a9cf-4f7a-ac24-8c0e253542ed\n"
            "tags: [🐾, 'a:b'] # untouched\r\n"
            "title: 'Old' # comment\ncreated: 2026-12-29T05:30:00+05:30\r\n"
            "---\r\nfirst\nsecond  \r\n";
        QFile file(temp.filePath("entry.md"));
        QVERIFY(file.open(QIODevice::WriteOnly));
        QCOMPARE(file.write(bytes), bytes.size());
        file.close();
        EntryDocument doc;
        QCOMPARE(EntryStore::load(file.fileName(), doc), QString());
        doc.entry.title = "New 🖋";
        QCOMPARE(EntryStore::save(temp.path(), doc), QString());
        QCOMPARE(doc.original, QByteArray(bytes).replace("'Old'", "\"New 🖋\""));
        doc.text = "Changed\n";
        QCOMPARE(EntryStore::save(temp.path(), doc), QString());
        QCOMPARE(EntryStore::load(file.fileName(), doc), QString());
        QCOMPARE(doc.text, "Changed\n");
        QCOMPARE(doc.markdown(), "Changed\n");
        QCOMPARE(doc.entry.title, "New 🖋");
    }

    void editedWindowsBody()
    {
        QTemporaryDir temp;
        EntryDocument doc;
        doc.text = "a\r\nb\r\n";
        QCOMPARE(EntryStore::save(temp.path(), doc), QString());
        doc.text = "changed\n\n---\n";
        QCOMPARE(EntryStore::save(temp.path(), doc), QString());
        QCOMPARE(EntryStore::load(temp.filePath(doc.entry.fileName), doc), QString());
        QCOMPARE(doc.text, "changed\n\n---\n");
        QCOMPARE(doc.markdown(), "changed\r\n\r\n---\r\n");
    }

    void invalidTextDoesNotOverwrite()
    {
        QTemporaryDir temp;
        MarkdownFiles files;
        const auto url = QUrl::fromLocalFile(temp.filePath("notes.md"));
        QCOMPARE(files.write(url, "original"), QString());
        QVERIFY(!files.write(url, QString(QChar::Null)).isEmpty());
        QFile original(url.toLocalFile());
        QVERIFY(original.open(QIODevice::ReadOnly));
        QCOMPARE(original.readAll(), "original");
        EntryDocument doc;
        doc.text = "original";
        QCOMPARE(EntryStore::save(temp.path(), doc), QString());
        const auto revision = doc.original;
        doc.text.append(QChar::Null);
        QVERIFY(!EntryStore::save(temp.path(), doc).isEmpty());
        QCOMPARE(doc.original, revision);
        QFile file(temp.filePath(doc.entry.fileName));
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.readAll(), revision);
    }

    void rejectNotebookExport()
    {
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        QFile config(temp.filePath("notebook.json"));
        QVERIFY(config.open(QIODevice::WriteOnly));
        config.close();
        MarkdownFiles files;
        for (const auto folder : {"entries", ".trash"}) {
            QVERIFY(QDir(temp.path()).mkdir(folder));
            const auto path = temp.filePath(QString(folder) + "/page.md");
            QFile file(path);
            QVERIFY(file.open(QIODevice::WriteOnly));
            QCOMPARE(file.write("metadata"), 8);
            file.close();
            QVERIFY(!files.write(QUrl::fromLocalFile(path), "body only").isEmpty());
            QVERIFY(file.open(QIODevice::ReadOnly));
            QCOMPARE(file.readAll(), "metadata");
        }
    }

    void malformedEntries()
    {
        QTemporaryDir temp;
        EntryDocument doc;
        doc.text = "keep";
        QFile file(temp.filePath("bad.md"));
        const QList<QByteArray> samples = {
            "plain Markdown", "---\ninvalid: [\n---\n",
            "---\ntitle: A\ntitle: B\n---\n", QByteArray("invalid\xff"),
            QByteArray("zero\0byte", 9)
        };
        for (const auto &bytes : samples) {
            QVERIFY(file.open(QIODevice::WriteOnly));
            QCOMPARE(file.write(bytes), bytes.size());
            file.close();
            QVERIFY(!EntryStore::load(file.fileName(), doc).isEmpty());
            QCOMPARE(doc.text, "keep");
            QVERIFY(file.open(QIODevice::ReadOnly));
            QCOMPARE(file.readAll(), bytes);
            file.close();
        }
    }

    void rejectUnsafeExport()
    {
        QTemporaryDir temp;
        MarkdownFiles files;
        const auto url = QUrl::fromLocalFile(temp.filePath("source.md"));
        QCOMPARE(files.write(url, "original"), QString());
        const auto link = temp.filePath("link.md");
        QVERIFY(QFile::link(url.toLocalFile(), link));
        QVERIFY(!files.write(QUrl::fromLocalFile(link), "new").isEmpty());
        QFile original(url.toLocalFile());
        QVERIFY(original.open(QIODevice::ReadOnly));
        QCOMPARE(original.readAll(), "original");
        QVERIFY(!files.write(QUrl::fromLocalFile(temp.filePath("missing/file.md")), "new").isEmpty());
        QVERIFY(!files.write(QUrl("file:relative.md"), "new").isEmpty());
        QVERIFY(!files.write(QUrl("https://example.org/note.md"), "new").isEmpty());
    }
};

QTEST_GUILESS_MAIN(MarkdownTests)
#include "tst_markdown.moc"
