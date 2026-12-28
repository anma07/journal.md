#include "ImageStore.h"

#include <QDir>
#include <QImageReader>
#include <QSaveFile>
#include <QUuid>

namespace {
QString store(const QUrl &base, const QByteArray &format, QFile *source,
              const QImage &image, QString &error)
{
    QDir entries(base.toLocalFile());
    if (!base.isLocalFile() || entries.dirName() != "entries" ||
        entries.canonicalPath() != entries.absolutePath() || !entries.cdUp()) {
        error = "The notebook’s entry folder is unavailable.";
        return {};
    }
    const QDir attachments(entries.filePath("attachments"));
    if (!attachments.exists() || attachments.canonicalPath() != attachments.absolutePath()) {
        error = "The notebook’s attachments folder is missing or unsafe.";
        return {};
    }

    const auto name = QUuid::createUuid().toString(QUuid::WithoutBraces)
        + "." + QString::fromLatin1(format);
    QSaveFile output(attachments.filePath(name));
    if (!output.open(QIODevice::WriteOnly)) {
        error = output.errorString();
        return {};
    }
    if (source) {
        while (!source->atEnd()) {
            const auto chunk = source->read(64 * 1024);
            if (chunk.isEmpty() || output.write(chunk) != chunk.size()) {
                error = "Could not copy the image.";
                return {};
            }
        }
        if (source->error() != QFileDevice::NoError || output.pos() != source->size()) {
            error = "The source image changed or could not be read.";
            return {};
        }
    } else if (!image.save(&output, "PNG")) {
        error = "Could not encode the clipboard image.";
        return {};
    }
    if (!output.commit()) {
        error = "Could not save the image. " + output.errorString();
        return {};
    }
    return "../attachments/" + name;
}
}

QString ImageStore::copy(const QUrl &base, const QUrl &source, QString &error)
{
    QFile file(source.toLocalFile());
    if (!source.isLocalFile() || !QFileInfo(file).isFile()) {
        error = "Choose a local image file.";
        return {};
    }
    if (!file.open(QIODevice::ReadOnly)) {
        error = file.errorString();
        return {};
    }
    QImageReader reader(&file);
    reader.setDecideFormatFromContent(true);
    const auto format = reader.format();
    static const QList<QByteArray> supported{"png", "jpeg", "webp", "gif", "bmp"};
    if (!supported.contains(format) || reader.read().isNull()) {
        error = "Cannot read this image. Choose a PNG, JPEG, WebP, GIF or BMP file.";
        return {};
    }
    if (!file.seek(0)) {
        error = file.errorString();
        return {};
    }
    return store(base, format, &file, {}, error);
}

QString ImageStore::paste(const QUrl &base, const QImage &image, QString &error)
{
    if (image.isNull()) {
        error = "Could not read the image data.";
        return {};
    }
    return store(base, "png", nullptr, image, error);
}
