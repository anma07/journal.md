#include "EntryModel.h"
#include <QDir>
#include <QSet>
#include <QUrl>

EntryModel::EntryModel()
{
    m_timer.setSingleShot(true);
    m_timer.setInterval(1500);
    connect(&m_timer, &QTimer::timeout, this, &EntryModel::save);
}

int EntryModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_entries.size();
}

QHash<int, QByteArray> EntryModel::roleNames() const
{
    return {{Qt::DisplayRole, "title"}, {Qt::UserRole, "date"}};
}

QVariant EntryModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_entries.size())
        return {};
    const auto &entry = m_entries.at(index.row());
    if (role == Qt::DisplayRole)
        return entry.title;
    if (role == Qt::UserRole)
        return entry.created.toLocalTime().toString("dd MMM yyyy");
    return {};
}

QString EntryModel::status() const
{
    if (m_failed)
        return "Save failed";
    if (m_dirty)
        return "Unsaved";
    return m_current < 0 ? "New page" : "Saved";
}

QStringList EntryModel::deleted() const
{
    QStringList labels;
    for (const auto &entry : m_deleted)
        labels << (entry.title.isEmpty() ? QString("Untitled") : entry.title)
            + " [" + entry.created.toLocalTime().toString("dd MMM yyyy hh:mm") + "]";
    return labels;
}

bool EntryModel::fail(QString message)
{
    emit problem(message);
    return false;
}

void EntryModel::openNotebook(QUrl location)
{
    if (!save())
        return;
    const QDir root(location.toLocalFile());
    const QFileInfo entries(root.filePath("entries"));
    if (!location.isLocalFile() || !root.isAbsolute() || !entries.isDir()
        || !entries.isReadable() || entries.canonicalFilePath() != entries.absoluteFilePath()) {
        fail("Notebook entries are unavailable. Check the folder and its permissions.");
        return;
    }
    m_folder = root.filePath("entries");
    m_trash = root.filePath(".trash");
    refresh();
}

void EntryModel::refresh(QString preferred)
{
    beginResetModel();
    QStringList warnings;
    QSet<QUuid> ids;
    auto scan = [&](const QString &folder, QList<Entry> &rows) {
        rows.clear();
        QDir dir(folder);
        const QFileInfo info(folder);
        if (!dir.exists() || !dir.isReadable() || info.isSymLink()) {
            if (folder == m_folder || info.exists() || info.isSymLink())
                warnings << "Cannot read " + folder;
            return;
        }
        const auto files = dir.entryList({"*.md", "*.markdown"}, QDir::Files);
        for (const auto &name : files) {
            EntryDocument doc;
            auto error = EntryStore::load(dir.filePath(name), doc);
            if (!error.isEmpty()) {
                warnings << name + ": " + error;
                continue;
            }
            if (ids.contains(doc.entry.id))
                warnings << name + ": Duplicate ID. Files are kept separate by path.";
            ids.insert(doc.entry.id);
            rows.append(doc.entry);
        }
        std::stable_sort(rows.begin(), rows.end(), [](const Entry &a, const Entry &b) {
            return a.created > b.created;
        });
    };
    scan(m_folder, m_entries);
    scan(m_trash, m_deleted);
    m_current = -1;
    m_doc = {};
    endResetModel();
    emit trashChanged();
    int row = 0;
    for (int i = 0; i < m_entries.size(); ++i)
        if (m_entries[i].fileName == preferred)
            row = i;
    if (m_entries.isEmpty() || !selectPage(row)) {
        emit loaded();
        emit stateChanged();
    }
    if (!warnings.isEmpty())
        emit problem(warnings.join('\n'));
}

bool EntryModel::selectPage(int row)
{
    if (row < 0 || row >= m_entries.size())
        return false;
    const auto fileName = m_entries.at(row).fileName;
    if (!save())
        return false;
    EntryDocument next;
    auto error = EntryStore::load(QDir(m_folder).filePath(fileName), next);
    if (!error.isEmpty())
        return fail(error);
    m_doc = next;
    m_current = row;
    m_entries[row] = next.entry;
    emit dataChanged(index(row), index(row));
    emit loaded();
    emit stateChanged();
    return true;
}

bool EntryModel::newPage(QString title, QString body)
{
    if (!save())
        return false;
    EntryDocument next;
    next.entry.title = title;
    next.text = body;
    auto error = EntryStore::save(m_folder, next);
    if (!error.isEmpty())
        return fail(error);
    beginInsertRows({}, 0, 0);
    m_entries.prepend(next.entry);
    m_current = 0;
    m_doc = next;
    endInsertRows();
    emit loaded();
    emit stateChanged();
    return true;
}

void EntryModel::edit(QString title, QString body)
{
    if (title == m_doc.entry.title && body == m_doc.text)
        return;
    m_doc.entry.title = title;
    m_doc.text = body;
    if (m_current >= 0 && m_entries.at(m_current).title != title) {
        m_entries[m_current].title = title;
        emit dataChanged(index(m_current), index(m_current), {Qt::DisplayRole});
    }
    m_dirty = true;
    if (!m_failed)
        m_timer.start();
    emit stateChanged();
}

bool EntryModel::save()
{
    m_timer.stop();
    if (!m_dirty)
        return true;
    auto error = EntryStore::save(m_folder, m_doc);
    if (!error.isEmpty()) {
        m_failed = true;
        emit stateChanged();
        return fail(error);
    }
    m_failed = m_dirty = false;
    if (m_current < 0) {
        beginInsertRows({}, 0, 0);
        m_entries.prepend(m_doc.entry);
        m_current = 0;
        endInsertRows();
    }
    emit stateChanged();
    return true;
}

void EntryModel::saveCopy()
{
    EntryDocument copy;
    copy.entry.title = title();
    copy.text = body();
    auto error = EntryStore::save(m_folder, copy);
    if (!error.isEmpty()) {
        fail(error);
        return;
    }
    m_timer.stop();
    m_dirty = m_failed = false;
    refresh(copy.entry.fileName);
}

void EntryModel::removeCurrent()
{
    if (!save() || m_current < 0)
        return;
    if (QFileInfo(m_trash).isSymLink() || (!QDir(m_trash).exists() && !QDir().mkdir(m_trash))) {
        fail("Cannot create notebook trash.");
        return;
    }
    auto error = EntryStore::move(m_folder, m_trash, m_doc);
    if (!error.isEmpty()) {
        fail(error);
        return;
    }
    refresh();
}

void EntryModel::recover(int row)
{
    if (row < 0 || row >= m_deleted.size() || !save())
        return;
    const auto fileName = m_deleted.at(row).fileName;
    EntryDocument doc;
    auto error = EntryStore::load(QDir(m_trash).filePath(fileName), doc);
    if (error.isEmpty())
        error = EntryStore::move(m_trash, m_folder, doc);
    if (!error.isEmpty()) {
        fail(error);
        return;
    }
    refresh(fileName);
}

bool EntryModel::canExport(QUrl target) const
{
    const QFileInfo file(target.toLocalFile());
    const auto parent = file.dir().canonicalPath();
    return target.isLocalFile() && file.isAbsolute() && !file.isSymLink()
        && !parent.isEmpty() && parent != m_folder && parent != m_trash;
}

// Build a temporary snapshot only while the search dialog is open. Read the
// current draft directly so searching never requires a save or resets undo.
QVariantList EntryModel::searchEntries() const
{
    QVariantList results;
    for (int i = 0; i < m_entries.size(); ++i) {
        const auto &entry = m_entries.at(i);
        EntryDocument document;
        QString error;
        if (i == m_current)
            document = m_doc;
        else
            error = EntryStore::load(QDir(m_folder).filePath(entry.fileName), document);

        const auto &metadata = error.isEmpty() ? document.entry : entry;
        results.append(QVariantMap{
            {"row", i},
            {"title", metadata.title},
            {"day", metadata.created.toLocalTime().date().toString(Qt::ISODate)},
            {"body", document.text},
            {"error", error}
        });
    }
    return results;
}
