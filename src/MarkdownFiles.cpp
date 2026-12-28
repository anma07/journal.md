#include "MarkdownFiles.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QStringDecoder>

QVariantMap MarkdownFiles::read(const QUrl &url) const
{
    QFile file(url.toLocalFile());
    if (!url.isLocalFile() || !QFileInfo(file).isAbsolute() || !QFileInfo(file).isFile())
        return {{"error", "Choose a local Markdown file."}};
    if (!file.open(QIODevice::ReadOnly))
        return {{"error", file.errorString()}};

    const auto bytes = file.readAll();
    if (file.error() != QFileDevice::NoError)
        return {{"error", file.errorString()}};
    if (!bytes.isValidUtf8() || bytes.contains('\0'))
        return {{"error", "The file must contain UTF-8 text."}};

    QStringDecoder decode(QStringDecoder::Utf8, QStringConverter::Flag::ConvertInitialBom);
    const QString body = decode(bytes);
    return {{"title", QFileInfo(file).completeBaseName()}, {"body", body}};
}

QString MarkdownFiles::write(const QUrl &url, const QString &text) const
{
    const QFileInfo target(url.toLocalFile());
    const auto suffix = target.suffix().toLower();
    if (!url.isLocalFile() || (suffix != "md" && suffix != "markdown"))
        return "Choose a local .md or .markdown file.";

    if (!target.isAbsolute() || target.isSymLink() || (target.exists() && !target.isFile()))
        return "Choose a regular file, not a link or directory.";
    if (!text.isValidUtf16() || text.contains(QChar::Null))
        return "Cannot export invalid Unicode or null characters.";

    const auto parent = target.dir().canonicalPath();
    if (parent.isEmpty())
        return "The export folder is missing or unavailable.";
    QDir folder(parent);
    if ((folder.dirName() == "entries" || folder.dirName() == ".trash") &&
        folder.cdUp() && folder.exists("notebook.json"))
        return "Export outside notebook entry and trash folders to preserve entry metadata.";

    QSaveFile file(url.toLocalFile());
    if (!file.open(QIODevice::WriteOnly))
        return file.errorString();
    const auto bytes = text.toUtf8();
    if (file.write(bytes) != bytes.size() || !file.commit())
        return file.errorString();
    return {};
}
