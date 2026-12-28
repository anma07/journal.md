#pragma once

#include <QDateTime>
#include <QUuid>

struct Entry {
    QString fileName;
    QUuid id;
    QString title;
    QDateTime created;
};

struct EntryDocument {
    Entry entry;
    QString text;
    QByteArray original;
    int titleLine = -1;
    int titleStart = 0;
    int titleLength = 0;
    QString originalTitle;
};

namespace EntryStore {
QString load(const QString &path, EntryDocument &document);
QString save(const QString &folder, EntryDocument &document);
QString move(const QString &from, const QString &to, const EntryDocument &document);
}
