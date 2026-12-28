#pragma once

#include <QColor>
#include <QUuid>
#include <QUrl>

struct Notebook {
    QUrl location;
    QUuid id;
    QString name;
    QColor tint;
    QByteArray revision;
};
