#include "models/EntryModel.h"
#include <QtTest>

class EntryTests : public QObject
{
    Q_OBJECT
    QTemporaryDir temp;
    QString folder;
    QUrl root;

private slots:
    void init()
    {
        QVERIFY(temp.isValid());
        const auto notebook = temp.filePath(QTest::currentTestFunction());
        QVERIFY(QDir().mkdir(notebook));
        folder = notebook + "/entries";
        QVERIFY(QDir().mkdir(folder));
        root = QUrl::fromLocalFile(notebook);
    }

    void lifecycle()
    {
        EntryModel pages;
        pages.openNotebook(root);
        QCOMPARE(pages.current(), -1);
        pages.edit("First", "# Hello\n\n**Bold**\n");
        QTRY_COMPARE_WITH_TIMEOUT(pages.rowCount(), 1, 3500);
        QCOMPARE(pages.status(), "Saved");
        QVERIFY(pages.newPage("Second", "More"));
        pages.edit("Second", "Edited");
        QVERIFY(pages.selectPage(1));
        QCOMPARE(pages.body(), "# Hello\n\n**Bold**\n");
        pages.removeCurrent();
        QCOMPARE(pages.deleted().size(), 1);
        QCOMPARE(pages.body(), "Edited");
        EntryModel reopened;
        reopened.openNotebook(root);
        QCOMPARE(reopened.rowCount(), 1);
        reopened.recover(0);
        QCOMPARE(reopened.rowCount(), 2);
        QCOMPARE(reopened.title(), "First");
        QCOMPARE(reopened.deleted().size(), 0);
    }

    void searchSnapshot()
    {
        EntryModel pages;
        pages.openNotebook(root);
        QVERIFY(pages.newPage("First", "Saved text"));
        QVERIFY(pages.newPage("Second", "Original"));
        pages.edit("Renamed", "Pending draft");
        const auto entries = pages.searchEntries();
        QCOMPARE(entries.first().toMap()["title"].toString(), "Renamed");
        QCOMPARE(entries.first().toMap()["body"].toString(), "Pending draft");
        QCOMPARE(entries.first().toMap()["day"].toString(), QDate::currentDate().toString(Qt::ISODate));
        QCOMPARE(entries.at(1).toMap()["body"].toString(), "Saved text");
        QCOMPARE(pages.status(), "Unsaved");
        pages.removeCurrent();
        QCOMPARE(pages.searchEntries().size(), entries.size() - 1);
    }

    void metadata()
    {
        const auto path = folder + "/external.md";
        QFile file(path);
        const QByteArray source = "---\r\nid: 5016b384-a9cf-4f7a-ac24-8c0e253542ed\r\n"
            "title: '🪴' # keep\r\ncreated: 2026-12-29T05:30:00+05:30\r\n"
            "custom:\r\n  tags: [one, two]\r\n---\r\nBody\r\n";
        QVERIFY(file.open(QIODevice::WriteOnly));
        QCOMPARE(file.write(source), source.size());
        file.close();
        EntryDocument doc;
        QCOMPARE(EntryStore::load(path, doc), QString());
        doc.entry.title = "New: 🪴";
        QCOMPARE(EntryStore::save(folder, doc), QString());
        QCOMPARE(doc.original, QByteArray(source).replace("'🪴'", "\"New: 🪴\""));
        doc.entry.title = "Again";
        QCOMPARE(EntryStore::save(folder, doc), QString());
        QCOMPARE(EntryStore::load(path, doc), QString());
        QCOMPARE(doc.entry.title, "Again");
        QCOMPARE(doc.text, "Body\n");
        QVERIFY(file.copy(folder + "/duplicate.md"));
        EntryModel pages;
        QSignalSpy errors(&pages, &EntryModel::problem);
        pages.openNotebook(root);
        QVERIFY(!errors.isEmpty());
        QVERIFY(errors.first().first().toString().contains("Duplicate"));
    }

    void missingFolder()
    {
        EntryModel pages;
        pages.openNotebook(root);
        QVERIFY(pages.newPage("Entry", "Original"));
        const auto path = folder + "/" + QDir(folder).entryList({"*.md"}).first();
        QVERIFY(QDir().rename(folder, folder + ".offline"));
        pages.edit("Entry", "Pending edits");
        QSignalSpy errors(&pages, &EntryModel::problem);
        QVERIFY(!pages.save());
        QVERIFY(pages.saveFailed());
        QVERIFY(!errors.isEmpty());
        pages.openNotebook(QUrl());
        QCOMPARE(pages.body(), "Pending edits");
        QVERIFY(QDir().rename(folder + ".offline", folder));
        EntryDocument doc;
        QCOMPARE(EntryStore::load(path, doc), QString());
        QCOMPARE(doc.text, "Original");
        QVERIFY(pages.save());
        QVERIFY(!pages.saveFailed());
        QCOMPARE(EntryStore::load(path, doc), QString());
        QCOMPARE(doc.text, "Pending edits");
    }

    void deletedOrReplacedFile()
    {
        EntryDocument doc;
        doc.text = "disk";
        QCOMPARE(EntryStore::save(folder, doc), QString());
        const auto path = folder + "/" + doc.entry.fileName;
        QVERIFY(QFile::rename(path, path + ".old"));
        doc.text = "draft";
        QVERIFY(!EntryStore::save(folder, doc).isEmpty());
        QVERIFY(!QFile::exists(path));
        QVERIFY(QFile::link(path + ".old", path));
        QVERIFY(!EntryStore::save(folder, doc).isEmpty());
        QVERIFY(QFileInfo(path).isSymLink());
        QFile original(path + ".old");
        QVERIFY(original.open(QIODevice::ReadOnly));
        QCOMPARE(original.readAll(), doc.original);
    }

    void restoreCollision()
    {
        EntryModel pages;
        pages.openNotebook(root);
        QVERIFY(pages.newPage("Keep", "Original"));
        const auto name = QDir(folder).entryList({"*.md"}).first();
        pages.removeCurrent();
        QCOMPARE(pages.deleted().size(), 1);
        QFile collision(folder + "/" + name);
        QVERIFY(collision.open(QIODevice::NewOnly | QIODevice::WriteOnly));
        QCOMPARE(collision.write("unrelated"), 9);
        collision.close();
        QSignalSpy errors(&pages, &EntryModel::problem);
        pages.recover(0);
        QCOMPARE(errors.size(), 1);
        QCOMPARE(pages.deleted().size(), 1);
        QVERIFY(collision.open(QIODevice::ReadOnly));
        QCOMPARE(collision.readAll(), "unrelated");
        collision.close();
        QVERIFY(collision.rename(collision.fileName() + ".keep"));
        pages.recover(0);
        QCOMPARE(pages.body(), "Original");
        QVERIFY(pages.deleted().isEmpty());
    }

    void conflict()
    {
        EntryModel pages;
        pages.openNotebook(root);
        QVERIFY(pages.newPage("Other", "unchanged"));
        QVERIFY(pages.newPage("Conflict", "before"));
        const auto files = QDir(folder).entryList({"*.md"}, QDir::Files);
        QString path;
        for (const auto &name : files) {
            EntryDocument doc;
            QCOMPARE(EntryStore::load(folder + "/" + name, doc), QString());
            if (doc.entry.title == "Conflict")
                path = folder + "/" + name;
        }
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        QCOMPARE(file.write("---\nbroken"), 10);
        file.close();
        pages.edit("Conflict", "local draft");
        QVERIFY(!pages.save());
        QCOMPARE(pages.rowCount(), 2);
        QVERIFY(!pages.selectPage(1));
        QVERIFY(!pages.newPage("Blocked", ""));
        QCOMPARE(pages.rowCount(), 2);
        pages.removeCurrent();
        QCOMPARE(pages.body(), "local draft");
        pages.saveCopy();
        QCOMPARE(pages.body(), "local draft");
        QCOMPARE(pages.status(), "Saved");
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.readAll(), "---\nbroken");
    }
};

QTEST_GUILESS_MAIN(EntryTests)
#include "tst_entries.moc"
