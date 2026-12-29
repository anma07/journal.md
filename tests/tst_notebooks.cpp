#include "core/JournalController.h"
#include "storage/NotebookStore.h"
#include "storage/EntryStore.h"
#include "storage/NotebookArchive.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>

class NotebookTests : public QObject
{
    Q_OBJECT
    QTemporaryDir temp;
    QUrl root;

private slots:
    void initTestCase()
    {
        QVERIFY(temp.isValid());
        root = QUrl::fromLocalFile(temp.path());
        QCoreApplication::setOrganizationName("JournalTest");
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, temp.path());
    }

    void init()
    {
        QSettings().clear();
    }

    void creationFolder()
    {
        JournalController first;
        QCOMPARE(first.creationFolder(), NotebookStore::defaultParent());
        QVERIFY(first.creationFolder().isLocalFile());

        const auto parent = QUrl::fromLocalFile(temp.filePath("My journals"));
        QVERIFY(QDir(temp.path()).mkdir("My journals"));
        QCOMPARE(first.createNotebook(parent, "Pages", Qt::blue), QString());
        JournalController reopened;
        QCOMPARE(reopened.creationFolder(), parent);

        Notebook other;
        QCOMPARE(NotebookStore::create(root, "Elsewhere", Qt::green, other), QString());
        QCOMPARE(reopened.openNotebook(other.location), QString());
        QCOMPARE(reopened.editNotebook(other.location, "Renamed", Qt::red), QString());
        QVERIFY(!reopened.createNotebook(root, "Elsewhere", Qt::blue).isEmpty());
        QCOMPARE(reopened.creationFolder(), parent);

        QVERIFY(QDir(temp.path()).rename("My journals", "Disconnected"));
        QVERIFY(!reopened.createNotebook(parent, "Missing", Qt::red).isEmpty());
        QVERIFY(!QDir(parent.toLocalFile()).exists());
        QCOMPARE(reopened.creationFolder(), parent);
        QCOMPARE(reopened.createNotebook(root, "Replacement", Qt::green), QString());
        QCOMPARE(JournalController().creationFolder(), root);
    }

    void restoreLastNotebook()
    {
        JournalController first;
        QSignalSpy opened(&first, &JournalController::opened);
        first.reopenLastNotebook();
        QVERIFY(opened.isEmpty());
        QCOMPARE(first.createNotebook(root, "Morning", Qt::red), QString());
        const auto morning = opened.first().first().toUrl();
        QCOMPARE(first.createNotebook(root, "Evening", Qt::blue), QString());
        QCOMPARE(first.openNotebook(morning), QString());
        QVERIFY(!first.openNotebook(QUrl::fromLocalFile(temp.filePath("Missing"))).isEmpty());

        JournalController restarted;
        QSignalSpy restored(&restarted, &JournalController::opened);
        restarted.reopenLastNotebook();
        QCOMPARE(restored.size(), 1);
        QCOMPARE(restored.first(), opened.last());

        QVERIFY(QDir(temp.path()).rename("Morning", "Moved morning"));
        JournalController offline;
        QSignalSpy unavailable(&offline, &JournalController::opened);
        offline.reopenLastNotebook();
        QVERIFY(unavailable.isEmpty());
        QCOMPARE(offline.notebooks()->rowCount(), 2);
    }

    void lifecycle()
    {
        JournalController first;
        QSignalSpy opened(&first, &JournalController::opened);
        QCOMPARE(first.createNotebook(root, "Daybook", Qt::red), QString());
        QCOMPARE(opened.size(), 1);
        const auto location = opened.first().first().toUrl();
        const auto id = opened.first().at(1).toString();
        QVERIFY(!first.createNotebook(root, "Daybook", Qt::red).isEmpty());
        QVERIFY(!first.createNotebook(root, "../escape", Qt::red).isEmpty());
        QCOMPARE(first.editNotebook(location, "Daily", Qt::green), QString());
        QCOMPARE(first.createNotebook(root, "Other", Qt::blue), QString());
        QCOMPARE(first.openNotebook(location), QString());
        JournalController next;
        auto *model = next.notebooks();
        QCOMPARE(model->rowCount(), 2);
        QCOMPARE(model->index(0).data(NotebookModel::Location).toUrl(), location);
        QCOMPARE(model->index(0).data(NotebookModel::Name).toString(), "Daily");
        QCOMPARE(model->find(location)->id.toString(), id);
        QCOMPARE(model->find(location)->tint, QColor(Qt::green));
        QVERIFY(QDir(temp.path()).rename("Daybook", "Moved"));
        JournalController offline;
        QCOMPARE(offline.notebooks()->rowCount(), 2);
        QVERIFY(!offline.notebooks()->index(0).data(NotebookModel::Available).toBool());
        QVERIFY(!offline.openNotebook(location).isEmpty());
        QCOMPARE(offline.openNotebook(QUrl::fromLocalFile(temp.filePath("Moved"))), QString());
    }

    void zipRoundTrip()
    {
        JournalController controller;
        QSignalSpy opened(&controller, &JournalController::opened);
        QCOMPARE(controller.createNotebook(root, "Travel", Qt::green), QString());
        const auto location = opened.first().first().toUrl();
        const QDir book(location.toLocalFile());
        const auto zip = QUrl::fromLocalFile(temp.filePath("Travel.zip"));
        EntryDocument entry;
        entry.entry.title = "Day one";
        entry.text = "![Sun](../attachments/sun.png)\n";
        QCOMPARE(EntryStore::save(book.filePath("entries"), entry), QString());
        QVERIFY(book.mkdir(".trash"));
        EntryDocument deleted;
        deleted.entry.title = "Day zero";
        QCOMPARE(EntryStore::save(book.filePath(".trash"), deleted), QString());
        QFile image(book.filePath("attachments/sun.png"));
        QVERIFY(image.open(QIODevice::WriteOnly));
        const QByteArray pixels(90000, char(0xff));
        QCOMPARE(image.write(pixels), pixels.size());
        image.close();
        QFile plain(book.filePath("entries/Café.markdown"));
        QVERIFY(plain.open(QIODevice::WriteOnly));
        const QByteArray body = "# Morning\r\n🌱\r\n";
        QCOMPARE(plain.write(body), body.size());
        plain.close();
        QVERIFY(!controller.exportNotebook(location, QUrl::fromLocalFile(book.filePath("test.zip"))).isEmpty());
        QCOMPARE(controller.exportNotebook(location, zip), QString());
        QCOMPARE(controller.importNotebook(zip), QString());
        QCOMPARE(opened.size(), 2);
        const QDir restored(opened.last().first().toUrl().toLocalFile());
        QCOMPARE(restored.dirName(), "Travel (2)");
        EntryDocument loaded;
        QCOMPARE(EntryStore::load(restored.filePath("entries/" + entry.entry.fileName), loaded), QString());
        QCOMPARE(loaded.original, entry.original);
        QCOMPARE(EntryStore::load(restored.filePath(".trash/" + deleted.entry.fileName), loaded), QString());
        QCOMPARE(loaded.original, deleted.original);
        QCOMPARE(EntryStore::load(restored.filePath("entries/Café.markdown"), loaded), QString());
        QCOMPARE(loaded.entry.journalDate, QDate::currentDate());
        QCOMPARE(loaded.entry.title, "Café");
        QCOMPARE(loaded.markdown().toUtf8(), body);
        QVERIFY(plain.open(QIODevice::ReadOnly));
        QCOMPARE(plain.readAll(), body);
        QFile restoredImage(restored.filePath("attachments/sun.png"));
        QVERIFY(restoredImage.open(QIODevice::ReadOnly));
        QCOMPARE(restoredImage.readAll(), pixels);
    }

    void failedZipImport()
    {
        Notebook book;
        QCOMPARE(NotebookStore::create(root, "Incompatible", Qt::red, book), QString());
        const auto zip = QUrl::fromLocalFile(temp.filePath("Bad.zip"));
        const QDir folder(book.location.toLocalFile());
        QFile broken(folder.filePath("entries/broken.md"));
        QVERIFY(broken.open(QIODevice::WriteOnly));
        broken.write("---\ntitle: [\n---\n");
        broken.close();
        QCOMPARE(NotebookArchive::write(book.location, zip), QString());
        Notebook result;
        QVERIFY(NotebookArchive::read(zip, root, result).contains("broken.md"));
        QVERIFY(!QFileInfo::exists(temp.filePath("Bad")));
        QVERIFY(QFile::link(broken.fileName(), folder.filePath("shortcut")));
        QVERIFY(!NotebookArchive::write(book.location, zip).isEmpty());
        QVERIFY(NotebookArchive::read(zip, root, result).contains("broken.md"));
        QFile invalid(zip.toLocalFile());
        QVERIFY(invalid.open(QIODevice::WriteOnly));
        invalid.write("Not a ZIP");
        invalid.close();
        QVERIFY(!NotebookArchive::read(zip, root, result).isEmpty());
        QVERIFY(!QFileInfo::exists(temp.filePath("Bad")));
    }

    void existingFolder()
    {
        QVERIFY(QDir(temp.path()).mkdir("Occupied"));
        QFile sentinel(temp.filePath("Occupied/notes.md"));
        QVERIFY(sentinel.open(QIODevice::WriteOnly));
        QCOMPARE(sentinel.write("personal"), 8);
        sentinel.close();
        Notebook book;
        QVERIFY(!NotebookStore::create(root, "Occupied", Qt::red, book).isEmpty());
        QVERIFY(!NotebookStore::create(root, "..", Qt::red, book).isEmpty());
        QVERIFY(!NotebookStore::create(root, "   ", Qt::red, book).isEmpty());
        QVERIFY(!NotebookStore::create(root, "Invalid", QColor(), book).isEmpty());
        QVERIFY(!QFileInfo::exists(temp.filePath("Occupied/notebook.json")));
        QVERIFY(sentinel.open(QIODevice::ReadOnly));
        QCOMPARE(sentinel.readAll(), "personal");
    }

    void damagedLayout()
    {
        Notebook book;
        QCOMPARE(NotebookStore::create(root, "Layout", Qt::red, book), QString());
        QDir dir(book.location.toLocalFile());
        QVERIFY(dir.rename("entries", "elsewhere"));
        Notebook loaded;
        QVERIFY(!NotebookStore::load(book.location, loaded).isEmpty());
        QVERIFY(QFile::link(dir.filePath("elsewhere"), dir.filePath("entries")));
        QVERIFY(!NotebookStore::load(book.location, loaded).isEmpty());
        QVERIFY(!NotebookStore::update(book, "Changed", Qt::green).isEmpty());
        QCOMPARE(book.name, "Layout");
        QFile config(dir.filePath("notebook.json"));
        QVERIFY(config.open(QIODevice::ReadOnly));
        QCOMPARE(config.readAll(), book.revision);
    }

    void unsupportedVersion()
    {
        Notebook book;
        QCOMPARE(NotebookStore::create(root, "Future", Qt::blue, book), QString());
        QFile file(temp.filePath("Future/notebook.json"));
        auto config = QJsonDocument::fromJson(book.revision).object();
        config.insert("formatVersion", 999);
        const auto bytes = QJsonDocument(config).toJson();
        QVERIFY(file.open(QIODevice::WriteOnly));
        QCOMPARE(file.write(bytes), bytes.size());
        file.close();
        QVERIFY(!NotebookStore::load(book.location, book).isEmpty());
        QVERIFY(!NotebookStore::update(book, "Changed", Qt::green).isEmpty());
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.readAll(), bytes);
    }

    void protectFiles()
    {
        Notebook book;
        QCOMPARE(NotebookStore::create(root, "Files", Qt::red, book), QString());
        QFile file(temp.filePath("Files/notebook.json"));
        auto json = QJsonDocument::fromJson(book.revision).object();
        json.insert("extra", "keep");
        QVERIFY(file.open(QIODevice::WriteOnly));
        QVERIFY(file.write(QJsonDocument(json).toJson()) > 0);
        file.close();
        QVERIFY(!NotebookStore::update(book, "Stale", Qt::blue).isEmpty());
        QCOMPARE(NotebookStore::load(book.location, book), QString());
        QCOMPARE(NotebookStore::update(book, "Fresh", Qt::blue), QString());
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(QJsonDocument::fromJson(file.readAll()).object()["extra"].toString(), "keep");
        file.close();
        QVERIFY(file.open(QIODevice::WriteOnly));
        QCOMPARE(file.write("{broken"), 7);
        file.close();
        QVERIFY(!NotebookStore::load(book.location, book).isEmpty());
        QVERIFY(!NotebookStore::update(book, "Overwrite", Qt::blue).isEmpty());
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.readAll(), "{broken");
    }
};

QTEST_GUILESS_MAIN(NotebookTests)
#include "tst_notebooks.moc"
