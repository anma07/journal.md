#pragma once

#include "models/NotebookModel.h"

class JournalController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(NotebookModel *notebooks READ notebooks CONSTANT)

public:
    JournalController();
    NotebookModel *notebooks() { return &m_books; }
    Q_INVOKABLE void reopenLastNotebook();
    Q_INVOKABLE QUrl creationFolder() const;
    Q_INVOKABLE QString displayFolder(const QUrl &folder) const;
    Q_INVOKABLE QString createNotebook(QUrl parentFolder, QString name, QColor tint);
    Q_INVOKABLE QString openNotebook(QUrl location);
    Q_INVOKABLE QString exportNotebook(const QUrl &location, const QUrl &destination);
    Q_INVOKABLE QString importNotebook(const QUrl &source);
    Q_INVOKABLE QString editNotebook(QUrl location, QString name, QColor tint);

signals:
    void opened(QUrl location, QString id, QString name, QColor tint);
    void settingsFailed();

private:
    NotebookModel m_books;
    void activate(const Notebook &book, const QUrl &createdIn = {});
};
