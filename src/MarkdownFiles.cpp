#include "MarkdownFiles.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>

QUrl MarkdownFiles::notebookImage(const QUrl &base, const QUrl &path) const
{
    // Automatically display only relative files inside this notebook.
    if (!base.isLocalFile() || !path.isRelative() || !path.authority().isEmpty()
        || path.path().startsWith('/'))
        return {};
    QDir notebook(base.toLocalFile());
    if (notebook.dirName() != "entries" || !notebook.cdUp())
        return {};
    const auto root = notebook.canonicalPath();
    const QFileInfo file(base.resolved(path).toLocalFile());
    const auto canonical = file.canonicalFilePath();
    if (root.isEmpty() || !canonical.startsWith(root + "/") || !file.isFile())
        return {};
    return QUrl::fromLocalFile(canonical);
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
