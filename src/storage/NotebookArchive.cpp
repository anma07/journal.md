#include "NotebookArchive.h"
#include "EntryStore.h"
#include "NotebookStore.h"

#include <QDir>
#include <QSaveFile>
#include <QSet>
#include <QTemporaryDir>
#include <archive.h>
#include <archive_entry.h>
#include <memory>

namespace {
constexpr qint64 maxBytes = 2LL * 1024 * 1024 * 1024;
constexpr qint64 maxTextBytes = 32LL * 1024 * 1024;
constexpr int maxItems = 10000;
constexpr int bufferSize = 64 * 1024;

QString zipError(archive *zip)
{
    const auto message = archive_error_string(zip);
    return message ? "ZIP error: " + QString::fromUtf8(message) : "Invalid or unreadable ZIP file.";
}

bool safeName(const QString &name)
{
    if (name.isEmpty() || name.contains('\\') || name.contains(':') || name.contains(QChar::Null))
        return false;
    const auto parts = name.split('/');
    if (parts.size() > 64)
        return false;
    for (const auto &part : parts)
        if (part.isEmpty() || part == "." || part == "..")
            return false;
    return true;
}

// Metadata and entries are parsed in memory. Attachments are streamed.
bool oversizedText(const QString &name, qint64 size)
{
    if (size <= maxTextBytes)
        return false;
    const auto file = QFileInfo(name);
    const auto suffix = file.suffix().toLower();
    return file.fileName() == "notebook.json" || suffix == "md" || suffix == "markdown";
}

QString pack(archive *zip, const QDir &root, const QDir &folder, int &count, qint64 &remaining)
{
    if (!folder.exists() || !folder.isReadable())
        return "Cannot read " + folder.path();
    const auto items = folder.entryInfoList(QDir::AllEntries | QDir::Hidden | QDir::System
                                            | QDir::NoDotAndDotDot);
    for (const auto &file : items) {
        const auto name = root.relativeFilePath(file.filePath());
        if (!safeName(name) || file.isSymLink() || (!file.isFile() && !file.isDir()))
            return "Cannot export an unsafe file or link: " + name;
        const auto size = file.isDir() ? 0 : file.size();
        if (oversizedText(name, size))
            return "ZIP text file exceeds 32 MiB: " + name;
        if (++count > maxItems || size > remaining)
            return "Notebook exceeds the ZIP limit of 10,000 items or 2 GiB.";
        remaining -= size;
        std::unique_ptr<archive_entry, decltype(&archive_entry_free)> entry(
            archive_entry_new(), archive_entry_free);
        archive_entry_set_pathname_utf8(entry.get(), name.toUtf8().constData());
        archive_entry_set_filetype(entry.get(), file.isDir() ? AE_IFDIR : AE_IFREG);
        archive_entry_set_perm(entry.get(), file.isDir() ? 0700 : 0600);
        archive_entry_set_size(entry.get(), size);
        archive_entry_set_mtime(entry.get(), file.lastModified().toSecsSinceEpoch(), 0);
        if (archive_write_header(zip, entry.get()) != ARCHIVE_OK)
            return zipError(zip);
        if (file.isDir()) {
            if (auto error = pack(zip, root, QDir(file.filePath()), count, remaining); !error.isEmpty())
                return error;
            continue;
        }
        QFile input(file.filePath());
        if (!input.open(QIODevice::ReadOnly))
            return name + ": " + input.errorString();
        qint64 written = 0;
        while (!input.atEnd()) {
            const auto chunk = input.read(bufferSize);
            if (chunk.isEmpty() || archive_write_data(zip, chunk.constData(), chunk.size()) != chunk.size())
                return "Cannot archive " + name;
            written += chunk.size();
        }
        if (written != size || input.error() != QFileDevice::NoError
            || QFileInfo(input).lastModified() != file.lastModified())
            return "File changed while exporting: " + name;
    }
    return {};
}

QString unpack(archive *zip, const QDir &stage)
{
    QSet<QString> names;
    qint64 remaining = maxBytes;
    archive_entry *entry = nullptr;
    int status;
    while ((status = archive_read_next_header(zip, &entry)) == ARCHIVE_OK) {
        const auto type = archive_entry_filetype(entry);
        const bool directory = type == AE_IFDIR;
        auto name = QString::fromUtf8(archive_entry_pathname_utf8(entry));
        if (directory && name.endsWith('/'))
            name.chop(1);
        if ((!directory && type != AE_IFREG) || archive_entry_symlink(entry)
            || archive_entry_hardlink(entry) || archive_entry_is_encrypted(entry)
            || !safeName(name) || names.contains(name))
            return "The ZIP contains an unsafe, encrypted or duplicate item.";
        const auto size = archive_entry_size(entry);
        if (oversizedText(name, size))
            return "ZIP text file exceeds 32 MiB: " + name;
        if (names.size() >= maxItems || size < 0 || size > remaining)
            return "ZIP exceeds the import limit of 10,000 items or 2 GiB.";
        names.insert(name);
        const auto path = stage.filePath(name);
        if (!QDir().mkpath(directory ? path : QFileInfo(path).absolutePath()))
            return "Cannot create the imported folder for " + name;
        if (directory)
            continue;
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly | QIODevice::NewOnly))
            return name + ": " + file.errorString();
        char buffer[bufferSize];
        qint64 written = 0;
        for (;;) {
            const auto length = archive_read_data(zip, buffer, sizeof(buffer));
            if (length < 0)
                return zipError(zip);
            if (!length)
                break;
            written += length;
            if (written > size || file.write(buffer, length) != length)
                return "Invalid file size or write failure: " + name;
        }
        if (written != size || !file.flush())
            return "Incomplete ZIP item: " + name;
        remaining -= written;
    }
    if (status != ARCHIVE_EOF || archive_read_close(zip) != ARCHIVE_OK)
        return zipError(zip);
    return {};
}

QString validateEntries(const QDir &root)
{
    for (const auto &part : {"entries", ".trash"}) {
        const QDir folder(root.filePath(part));
        if (root.exists(part) && !folder.exists())
            return QString("Expected a directory named ") + part;
        if (!folder.exists())
            continue;
        const auto files = folder.entryList({"*.md", "*.markdown"}, QDir::Files | QDir::Hidden);
        for (const auto &name : files) {
            const auto path = folder.filePath(name);
            EntryDocument doc;
            bool generated = false;
            const auto error = EntryStore::load(path, doc, &generated);
            if (!error.isEmpty())
                return name + ": " + error;
            if (generated) {
                // Only the private staging copy is modified. Keep its original filename.
                QSaveFile file(path);
                if (!file.open(QIODevice::WriteOnly) || file.write(doc.original) != doc.original.size()
                    || !file.commit())
                    return name + ": " + file.errorString();
            }
        }
    }
    return {};
}
}

QString NotebookArchive::write(const QUrl &location, const QUrl &destination)
{
    Notebook book;
    if (auto error = NotebookStore::load(location, book); !error.isEmpty())
        return error;
    const QDir root(book.location.toLocalFile());
    const QFileInfo target(destination.toLocalFile());
    const auto parent = target.dir().canonicalPath();
    if (!destination.isLocalFile() || !target.isAbsolute() || target.isSymLink()
        || target.suffix().toLower() != "zip" || parent.isEmpty()
        || parent == root.path() || parent.startsWith(root.path() + "/"))
        return "Choose a local .zip file outside the notebook.";
    QSaveFile file(target.filePath());
    if (!file.open(QIODevice::WriteOnly))
        return file.errorString();
    std::unique_ptr<archive, decltype(&archive_write_free)> zip(archive_write_new(), archive_write_free);
    if (archive_write_set_format_zip(zip.get()) != ARCHIVE_OK
        || archive_write_set_bytes_per_block(zip.get(), 0) != ARCHIVE_OK
        || archive_write_open_fd(zip.get(), file.handle()) != ARCHIVE_OK)
        return zipError(zip.get());
    int count = 0;
    qint64 remaining = maxBytes;
    if (auto error = pack(zip.get(), root, root, count, remaining); !error.isEmpty())
        return error;
    if (archive_write_close(zip.get()) != ARCHIVE_OK)
        return zipError(zip.get());
    return file.commit() ? QString() : file.errorString();
}

QString NotebookArchive::read(const QUrl &source, const QUrl &parent, Notebook &result)
{
    QFile input(source.toLocalFile());
    const QFileInfo info(input);
    QDir destination(parent.toLocalFile());
    if (!source.isLocalFile() || !info.isAbsolute() || !info.isFile()
        || info.suffix().toLower() != "zip" || !input.open(QIODevice::ReadOnly))
        return "Choose a readable local ZIP file.";
    std::unique_ptr<archive, decltype(&archive_read_free)> zip(archive_read_new(), archive_read_free);
    if (archive_read_support_format_zip_seekable(zip.get()) != ARCHIVE_OK
        || archive_read_open_fd(zip.get(), input.handle(), bufferSize) != ARCHIVE_OK)
        return zipError(zip.get());

    if (parent == NotebookStore::defaultParent() && !destination.exists()
        && !QDir().mkpath(destination.path()))
        return "Cannot create the default notebook folder.";
    if (!parent.isLocalFile() || !destination.isAbsolute() || destination.canonicalPath().isEmpty())
        return "Notebook folder unavailable. Check the creation folder.";
    destination.setPath(destination.canonicalPath());
    QTemporaryDir temp(destination.filePath(".journal-import-XXXXXX"));
    if (!temp.isValid())
        return temp.errorString();
    QDir root(temp.filePath("notebook"));
    if (!QDir().mkdir(root.path()))
        return "Could not create an import folder.";
    if (auto error = unpack(zip.get(), root); !error.isEmpty())
        return error;
    if (!root.exists("notebook.json")) {
        const auto items = root.entryList(QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot);
        if (items.size() != 1 || !root.cd(items.first()))
            return "Expected one journal.md notebook in the ZIP.";
    }
    Notebook book;
    if (auto error = NotebookStore::load(QUrl::fromLocalFile(root.path()), book); !error.isEmpty())
        return error;
    if (auto error = validateEntries(root); !error.isEmpty())
        return error;

    // Publish only a complete, validated notebook, without merging into an existing folder.
    auto base = info.completeBaseName().trimmed();
    if (!safeName(base) || base.startsWith('.'))
        base = "Imported notebook";
    auto name = base;
    for (int n = 2; destination.exists(name) || QFileInfo(destination.filePath(name)).isSymLink(); ++n)
        name = base + " (" + QString::number(n) + ")";
    const auto path = destination.filePath(name);
    if (!QDir().rename(root.path(), path))
        return "Could not move the imported notebook into " + path;
    book.location = QUrl::fromLocalFile(path);
    result = book;
    return {};
}
