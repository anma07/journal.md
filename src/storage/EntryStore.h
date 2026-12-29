#pragma once

#include <QDateTime>
#include <QUuid>

struct Entry {
    QString fileName;
    QUuid id;
    QString title;
    QDateTime created;
    QDate journalDate;

    QDate day() const
    {
        if (journalDate.isValid())
            return journalDate;
        return created.isValid() ? created.toLocalTime().date() : QDate::currentDate();
    }
};

struct EntryDocument {
    Entry entry;
    QString text;
    QByteArray original;
    qsizetype bodyStart = 0;

    QString markdown() const;
};

namespace EntryStore {
// Only import may generate missing front matter. Normal loads remain strict.
QString load(const QString &path, EntryDocument &document, bool *generateMissing = nullptr);
QString save(const QString &folder, EntryDocument &document, bool asCopy = false);
QString move(const QString &from, const QString &to, const EntryDocument &document);
}
