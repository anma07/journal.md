#pragma once

#include <QObject>
#include <QQmlEngine>
#include <QUrl>

class MarkdownFiles : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    Q_INVOKABLE QUrl notebookImage(const QUrl &base, const QUrl &path) const;
    Q_INVOKABLE QString write(const QUrl &url, const QString &text) const;
};
