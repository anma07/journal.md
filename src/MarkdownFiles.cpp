#include "MarkdownFiles.h"

#include <QFile>
#include <QFileInfo>
#include <QSaveFile>

QVariantMap MarkdownFiles::read(const QUrl &url) const
{
    QFile file(url.toLocalFile());
    if (!url.isLocalFile() || !QFileInfo(file).isFile())
        return {{"error", "Choose a local Markdown file."}};
    if (!file.open(QIODevice::ReadOnly))
        return {{"error", file.errorString()}};

    const auto bytes = file.readAll();
    if (file.error() != QFileDevice::NoError)
        return {{"error", file.errorString()}};
    if (!bytes.isValidUtf8() || bytes.contains('\0'))
        return {{"error", "The file must contain UTF-8 text."}};

    return {{"title", QFileInfo(file).completeBaseName()},
            {"body", QString::fromUtf8(bytes)},
            {"base", url.adjusted(QUrl::RemoveFilename)}};
}

QString MarkdownFiles::write(const QUrl &url, const QString &text) const
{
    const auto suffix = QFileInfo(url.toLocalFile()).suffix().toLower();
    if (!url.isLocalFile() || (suffix != "md" && suffix != "markdown"))
        return "Choose a local .md or .markdown file.";

    QSaveFile file(url.toLocalFile());
    if (!file.open(QIODevice::WriteOnly))
        return file.errorString();
    const auto bytes = text.toUtf8();
    if (file.write(bytes) != bytes.size() || !file.commit())
        return file.errorString();
    return {};
}
