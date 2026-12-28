#include "NotebookModel.h"

int NotebookModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_books.size();
}

QHash<int, QByteArray> NotebookModel::roleNames() const
{
    return {{Location, "location"}, {Name, "name"}, {Tint, "tint"}, {Available, "available"}};
}

QVariant NotebookModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_books.size())
        return {};
    const auto &book = m_books.at(index.row());
    switch (role) {
    case Location: return book.location;
    case Name: return book.name;
    case Tint: return book.tint;
    case Available: return !book.id.isNull();
    default: return {};
    }
}

const Notebook *NotebookModel::find(const QUrl &location) const
{
    for (const auto &book : m_books)
        if (book.location == location)
            return &book;
    return nullptr;
}

void NotebookModel::remember(const Notebook &book)
{
    beginResetModel();
    m_books.removeIf([&](const Notebook &item) { return item.location == book.location; });
    m_books.prepend(book);
    endResetModel();
}

void NotebookModel::replace(const Notebook &book)
{
    for (int i = 0; i < m_books.size(); ++i) {
        if (m_books.at(i).location == book.location) {
            m_books[i] = book;
            emit dataChanged(index(i), index(i));
            return;
        }
    }
}

QStringList NotebookModel::paths() const
{
    QStringList result;
    for (const auto &book : m_books)
        result.append(book.location.toLocalFile());
    return result;
}
