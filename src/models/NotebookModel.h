#pragma once

#include "core/Notebook.h"
#include <QAbstractListModel>
#include <QtQml/qqmlregistration.h>

class NotebookModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ANONYMOUS

public:
    enum Role { Location = Qt::UserRole + 1, Name, Tint, Available };
    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    const Notebook *find(const QUrl &location) const;
    const Notebook *mostRecent() const { return m_books.isEmpty() ? nullptr : &m_books.first(); }
    void remember(const Notebook &book);
    void replace(const Notebook &book);
    QStringList paths() const;

private:
    QList<Notebook> m_books;
};
