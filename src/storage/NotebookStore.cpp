#include "NotebookStore.h"

#include <QDir>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>

namespace {
QString configPath(const Notebook &book)
{
    return QDir(book.location.toLocalFile()).filePath("notebook.json");
}

QString validate(const QString &name, QColor tint)
{
    if (name.trimmed().isEmpty() || name.contains(QChar::Null))
        return "Enter a notebook name.";
    if (!tint.isValid() || tint.alpha() != 255)
        return "Choose an opaque notebook colour.";
    return {};
}

QString save(Notebook &book)
{
    const QFileInfo root(book.location.toLocalFile());
    if (!book.location.isLocalFile() || !root.isAbsolute() || !root.isDir()
        || root.canonicalFilePath() != root.absoluteFilePath())
        return "Notebook folder moved or unavailable. Reopen the notebook first.";

    auto config = QJsonDocument::fromJson(book.revision).object();
    if (!book.revision.isEmpty() && config.isEmpty())
        return "Invalid notebook configuration. No files were changed.";
    config.insert("formatVersion", 1);
    config.insert("id", book.id.toString(QUuid::WithoutBraces));
    config.insert("name", book.name);
    config.insert("color", book.tint.name());
    const auto bytes = QJsonDocument(config).toJson();

    if (QFileInfo(configPath(book)).isSymLink())
        return "The notebook configuration cannot be a symbolic link.";
    QSaveFile file(configPath(book));
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size())
        return file.errorString();

    // Compare immediately before replacing the configuration.
    QFile existing(configPath(book));
    if (QFileInfo(existing).isSymLink())
        return "The notebook configuration cannot be a symbolic link.";
    if (book.revision.isEmpty()) {
        if (existing.exists())
            return "The notebook configuration already exists.";
    } else {
        if (!QFileInfo(existing).isFile() || !existing.open(QIODevice::ReadOnly)
            || existing.readAll() != book.revision || existing.error() != QFileDevice::NoError)
            return "The configuration changed or is unavailable. Reopen the notebook first.";
        existing.close();
    }
    if (!file.commit())
        return file.errorString();
    book.revision = bytes;
    return {};
}
}

QString NotebookStore::load(const QUrl &location, Notebook &result)
{
    const QFileInfo folder(location.toLocalFile());
    if (!location.isLocalFile() || !folder.isAbsolute() || !folder.isDir())
        return "Notebook folder unavailable. Check its location or reconnect the drive.";

    Notebook book;
    book.location = QUrl::fromLocalFile(folder.canonicalFilePath());
    const QDir dir(book.location.toLocalFile());
    for (const auto &part : {"entries", "attachments"}) {
        const QFileInfo subdir(dir.filePath(part));
        if (!subdir.isDir() || subdir.isSymLink() || !subdir.isReadable())
            return "Expected readable entries and attachments directories in the notebook folder.";
    }
    QFile file(configPath(book));
    if (!QFileInfo(file).isFile() || QFileInfo(file).isSymLink())
        return "Expected a regular notebook.json file.";
    if (!file.open(QIODevice::ReadOnly))
        return file.errorString();
    book.revision = file.readAll();
    if (file.error() != QFileDevice::NoError)
        return file.errorString();
    const auto config = QJsonDocument::fromJson(book.revision).object();
    book.id = QUuid(config.value("id").toString());
    book.name = config.value("name").toString();
    book.tint = QColor(config.value("color").toString());
    if (!book.revision.isValidUtf8() || config.value("formatVersion").toInt() != 1
        || book.id.isNull() || !validate(book.name, book.tint).isEmpty())
        return "Invalid or unsupported notebook.json. No files were changed.";
    result = book;
    return {};
}

QUrl NotebookStore::defaultParent()
{
    auto documents = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    if (documents.isEmpty())
        documents = QDir::homePath();
    return QUrl::fromLocalFile(QDir(documents).filePath("journal.md"));
}

QString NotebookStore::create(const QUrl &parent, QString name, QColor tint, Notebook &result)
{
    name = name.trimmed();
    if (auto error = validate(name, tint); !error.isEmpty())
        return error;
    if (name == "." || name == ".." || name.contains('/') || name.contains('\\'))
        return "Use a folder name without path separators.";
    QDir dir(parent.toLocalFile());
    if (!parent.isLocalFile() || !dir.isAbsolute())
        return "Choose a local notebook folder.";
    if (!dir.exists() && parent == defaultParent() && !QDir().mkpath(dir.absolutePath()))
        return "Cannot create the default folder. Choose another location.";
    if (!dir.exists() || dir.canonicalPath().isEmpty())
        return "Folder unavailable. Reconnect the drive or choose another location.";
    if (!dir.mkdir(name))
        return "Cannot create this folder. Check permissions or choose a different name.";

    QDir root(dir.filePath(name));
    Notebook book{QUrl::fromLocalFile(root.canonicalPath()), QUuid::createUuid(), name, tint, {}};
    QString error;
    const bool madeEntries = root.mkdir("entries");
    const bool madeAttachments = madeEntries && root.mkdir("attachments");
    if (!madeAttachments)
        error = "Cannot create notebook subdirectories.";
    else
        error = save(book);
    if (!error.isEmpty()) {
        // Only remove empty directories from this creation attempt.
        if (madeAttachments)
            root.rmdir("attachments");
        if (madeEntries)
            root.rmdir("entries");
        if (!dir.rmdir(name))
            error += " A partial folder remains at " + root.path();
        return error;
    }
    result = book;
    return {};
}

QString NotebookStore::update(Notebook &notebook, QString name, QColor tint)
{
    name = name.trimmed();
    if (auto error = validate(name, tint); !error.isEmpty())
        return error;
    if (notebook.revision.isEmpty())
        return "Reopen the notebook before editing.";
    Notebook updated;
    if (auto error = load(notebook.location, updated); !error.isEmpty())
        return error;
    if (updated.location != notebook.location || updated.revision != notebook.revision)
        return "The notebook has changed. Reopen it before editing.";
    updated.name = name;
    updated.tint = tint;
    if (auto error = save(updated); !error.isEmpty())
        return error;
    notebook = updated;
    return {};
}
