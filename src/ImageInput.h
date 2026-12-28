#pragma once

#include <QQuickItem>

class QMimeData;

class ImageInput : public QQuickItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QUrl base MEMBER m_base REQUIRED)
    Q_PROPERTY(bool hovering READ hovering NOTIFY hoveringChanged)

public:
    ImageInput();
    bool hovering() const { return m_hovering; }
    Q_INVOKABLE bool paste();
    Q_INVOKABLE void insertFiles(const QList<QUrl> &files);

signals:
    void inserted(QString markdown, QPointF position, bool dropped);
    void problem(QString message);
    void hoveringChanged();

protected:
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dragMoveEvent(QDragMoveEvent *event) override;
    void dragLeaveEvent(QDragLeaveEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private:
    bool insert(const QList<QUrl> &files, const QImage &image, const QPointF *position);
    void setHovering(bool value);
    QUrl m_base;
    bool m_hovering = false;
};
