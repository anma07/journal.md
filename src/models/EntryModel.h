#pragma once

#include "storage/EntryStore.h"
#include <QAbstractListModel>
#include <QTimer>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

class EntryModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(int current READ current NOTIFY stateChanged)
    Q_PROPERTY(QString title READ title NOTIFY loaded)
    Q_PROPERTY(QString body READ body NOTIFY loaded)
    Q_PROPERTY(bool saveFailed READ saveFailed NOTIFY stateChanged)
    Q_PROPERTY(QString status READ status NOTIFY stateChanged)
    Q_PROPERTY(QStringList deleted READ deleted NOTIFY trashChanged)
    Q_PROPERTY(QUrl base READ base NOTIFY loaded)

public:
    EntryModel();
    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    int current() const { return m_current; }
    QString title() const { return m_doc.entry.title; }
    QString body() const { return m_doc.text; }
    QUrl base() const { return QUrl::fromLocalFile(m_folder + "/"); }
    bool saveFailed() const { return m_failed; }
    QString status() const;
    QStringList deleted() const;

    Q_INVOKABLE QVariantList searchEntries() const;
    Q_INVOKABLE void openNotebook(QUrl location);
    Q_INVOKABLE QString pageDate(int row) const;
    Q_INVOKABLE bool setPageDate(int row, const QString &isoDate);
    Q_INVOKABLE bool selectPage(int row);
    Q_INVOKABLE bool newPage(QString title, QString body);
    Q_INVOKABLE bool importPage(const QUrl &source);
    Q_INVOKABLE bool duplicateCurrent();
    Q_INVOKABLE void edit(QString title, QString body);
    Q_INVOKABLE bool save();
    Q_INVOKABLE void saveCopy();
    Q_INVOKABLE void removeCurrent();
    Q_INVOKABLE void recover(int row);
    Q_INVOKABLE QString markdown() const { return m_doc.markdown(); }
    Q_INVOKABLE bool canExport(QUrl target) const;

signals:
    void loaded();
    void stateChanged();
    void trashChanged();
    void problem(QString message);

private:
    bool addCopy(EntryDocument copy);
    void updateRow(int row, const Entry &entry);
    void refresh(QString preferred = {});
    bool fail(QString message);
    QTimer m_timer;
    QString m_folder;
    QString m_trash;
    QList<Entry> m_entries;
    QList<Entry> m_deleted;
    EntryDocument m_doc;
    int m_current = -1;
    bool m_dirty = false;
    bool m_failed = false;
};
