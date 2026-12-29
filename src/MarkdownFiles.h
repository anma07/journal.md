#pragma once

#include <QObject>
#include <QQmlEngine>
#include <QUrl>
#include <QVariantMap>

class MarkdownFiles : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    Q_INVOKABLE QUrl notebookImage(const QUrl &base, const QUrl &path) const;
    Q_INVOKABLE QUrl localImage(const QUrl &base, const QUrl &path) const
    {
        const auto url = base.resolved(path);
        return url.isLocalFile() ? url : QUrl();
    }
    Q_INVOKABLE QVariantMap read(const QUrl &url) const;
    Q_INVOKABLE QString write(const QUrl &url, const QString &text) const;
};
