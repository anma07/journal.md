#include "core/JournalController.h"
#include "storage/NotebookStore.h"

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
