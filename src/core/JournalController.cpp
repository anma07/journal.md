#include "JournalController.h"
#include "storage/NotebookStore.h"

#include <QSettings>

namespace {
constexpr auto recentKey = "library/recentPaths";
}

JournalController::JournalController()
{
    QSettings settings;
    const auto paths = settings.value(recentKey).toStringList();
    for (auto it = paths.crbegin(); it != paths.crend(); ++it) {
        const auto location = QUrl::fromLocalFile(*it);
        Notebook book;
        if (!NotebookStore::load(location, book).isEmpty()) {
            book.location = location;
            book.name = location.fileName();
            book.tint = Qt::gray;
        }
        m_books.remember(book);
    }
}

void JournalController::activate(const Notebook &book)
{
    m_books.remember(book);
    QSettings settings;
    settings.setValue(recentKey, m_books.paths());
    settings.sync();
    emit opened(book.location, book.id.toString(), book.name, book.tint);
    if (settings.status() != QSettings::NoError)
        emit settingsFailed();
}

QString JournalController::createNotebook(QUrl parentFolder, QString name, QColor tint)
{
    Notebook book;
    auto error = NotebookStore::create(parentFolder, name, tint, book);
    if (error.isEmpty())
        activate(book);
    return error;
}

QString JournalController::openNotebook(QUrl location)
{
    Notebook book;
    auto error = NotebookStore::load(location, book);
    if (error.isEmpty())
        activate(book);
    return error;
}

QString JournalController::editNotebook(QUrl location, QString name, QColor tint)
{
    const auto *current = m_books.find(location);
    if (!current)
        return "Notebook not found.";
    auto book = *current;
    auto error = NotebookStore::update(book, name, tint);
    if (error.isEmpty())
        m_books.replace(book);
    return error;
}
