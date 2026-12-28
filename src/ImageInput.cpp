#include "ImageInput.h"
#include "storage/ImageStore.h"

#include <QClipboard>
#include <QDragEnterEvent>
#include <QGuiApplication>
#include <QMimeData>

namespace {
QList<QUrl> localFiles(const QMimeData *data)
{
    QList<QUrl> files;
    for (const auto &url : data->urls())
        if (url.isLocalFile())
            files.append(url);
    return files;
}

void acceptCopy(QDropEvent *event)
{
    event->setDropAction(Qt::CopyAction);
    event->accept();
}
}

ImageInput::ImageInput()
{
    setFlag(ItemAcceptsDrops);
}

bool ImageInput::paste()
{
    const auto *data = QGuiApplication::clipboard()->mimeData();
    if (!data)
        return false;
    const auto files = localFiles(data);
    if (files.isEmpty() && !data->hasImage())
        return false;
    insert(files, files.isEmpty() ? qvariant_cast<QImage>(data->imageData()) : QImage(), nullptr);
    return true;
}

void ImageInput::insertFiles(const QList<QUrl> &files)
{
    if (!files.isEmpty())
        insert(files, {}, nullptr);
}

bool ImageInput::insert(const QList<QUrl> &files, const QImage &image, const QPointF *position)
{
    QStringList links;
    QStringList errors;
    auto append = [&](const QUrl &source) {
        QString error;
        const auto path = files.isEmpty() ? ImageStore::paste(m_base, image, error)
                                          : ImageStore::copy(m_base, source, error);
        if (path.isEmpty())
            errors << (source.isEmpty() ? error : source.fileName() + ": " + error);
        else
            links << "![Image](" + path + ")";
    };
    if (files.isEmpty())
        append({});
    else
        for (const auto &file : files)
            append(file);

    if (!links.isEmpty())
        emit inserted(links.join("\n\n"), position ? *position : QPointF(), position != nullptr);
    if (!errors.isEmpty())
        emit problem(errors.join('\n'));
    return !links.isEmpty();
}

void ImageInput::setHovering(bool value)
{
    if (m_hovering != value) {
        m_hovering = value;
        emit hoveringChanged();
    }
}

void ImageInput::dragEnterEvent(QDragEnterEvent *event)
{
    const auto *data = event->mimeData();
    if ((event->possibleActions() & Qt::CopyAction) &&
        (data->hasImage() || !localFiles(data).isEmpty())) {
        acceptCopy(event);
        setHovering(true);
    } else {
        event->ignore();
    }
}

void ImageInput::dragMoveEvent(QDragMoveEvent *event)
{
    acceptCopy(event);
}

void ImageInput::dragLeaveEvent(QDragLeaveEvent *)
{
    setHovering(false);
}

void ImageInput::dropEvent(QDropEvent *event)
{
    setHovering(false);
    const auto position = event->position();
    const auto files = localFiles(event->mimeData());
    const auto image = files.isEmpty() ? qvariant_cast<QImage>(event->mimeData()->imageData()) : QImage();
    if (insert(files, image, &position))
        acceptCopy(event);
    else
        event->ignore();
}
