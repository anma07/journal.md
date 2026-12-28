#include "ImageInput.h"
#include <QClipboard>
#include <QMimeData>
#include <QtTest>

class ImageTests : public QObject
{
    Q_OBJECT
    QTemporaryDir dir;
    QImage pixels{24, 16, QImage::Format_ARGB32};
    QUrl source;
    ImageInput input;

    QString path(const QSignalSpy &spy)
    {
        const auto link = spy.last().first().toString();
        return link.mid(9, link.size() - 10);
    }

private slots:
    void initTestCase()
    {
        QVERIFY(dir.isValid());
        QVERIFY(QDir(dir.path()).mkpath("book/entries"));
        QVERIFY(QDir(dir.path()).mkpath("book/attachments"));
        input.setProperty("base", QUrl::fromLocalFile(dir.filePath("book/entries/")));
        pixels.fill(Qt::red);
        source = QUrl::fromLocalFile(dir.filePath("a (copy).png"));
        QVERIFY(pixels.save(source.toLocalFile()));
    }

    void clipboard()
    {
        auto *clipboard = QGuiApplication::clipboard();
        QSignalSpy inserted(&input, &ImageInput::inserted);
        clipboard->setText("plain text");
        QVERIFY(!input.paste());
        QVERIFY(inserted.isEmpty());
        clipboard->setImage(pixels);
        QVERIFY(input.paste());
        QCOMPARE(inserted.size(), 1);
        QVERIFY(path(inserted).startsWith("../attachments/"));
        QImage loaded(dir.filePath("book/entries/" + path(inserted)));
        QCOMPARE(loaded.pixelColor(0, 0), QColor(Qt::red));
        auto *files = new QMimeData;
        files->setUrls({source});
        clipboard->setMimeData(files);
        QVERIFY(input.paste());
        QCOMPARE(inserted.size(), 2);
        clipboard->clear();
    }

    void drop()
    {
        QSignalSpy inserted(&input, &ImageInput::inserted);
        QMimeData mime;
        mime.setUrls({source});
        QDropEvent event(QPointF(12, 14), Qt::CopyAction | Qt::MoveAction, &mime,
                         Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(&input, &event);
        QCOMPARE(inserted.size(), 1);
        QCOMPARE(inserted.first().at(1).toPointF(), QPointF(12, 14));
        QVERIFY(inserted.first().at(2).toBool());
        QCOMPARE(event.dropAction(), Qt::CopyAction);
    }

    void invalidFile()
    {
        QSignalSpy inserted(&input, &ImageInput::inserted);
        QSignalSpy errors(&input, &ImageInput::problem);
        QFile file(dir.filePath("broken.png"));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("not an image");
        file.close();
        input.insertFiles({QUrl::fromLocalFile(file.fileName()), QUrl("https://example.org/file.png")});
        QCOMPARE(inserted.size(), 0);
        QCOMPARE(errors.size(), 1);
    }

    void moveNotebook()
    {
        QSignalSpy inserted(&input, &ImageInput::inserted);
        input.insertFiles({source});
        QCOMPARE(inserted.size(), 1);
        const auto first = path(inserted);
        input.insertFiles({source});
        QVERIFY(path(inserted) != first);
        QFile original(source.toLocalFile());
        QVERIFY(original.open(QIODevice::ReadOnly));
        const auto bytes = original.readAll();
        original.close();
        QVERIFY(QDir(dir.path()).rename("book", "moved"));
        QFile copy(dir.filePath("moved/entries/" + first));
        QVERIFY(copy.open(QIODevice::ReadOnly));
        QCOMPARE(copy.readAll(), bytes);
        QSignalSpy errors(&input, &ImageInput::problem);
        input.insertFiles({source});
        QCOMPARE(errors.size(), 1);
        QCOMPARE(inserted.size(), 2);
    }
};

QTEST_MAIN(ImageTests)
#include "tst_images.moc"
