#pragma once

#include <QQmlEngine>
#include <QGuiApplication>
#include <QInputMethod>
#include <QQuickTextDocument>
#include <QTextCursor>
#include <QTextDocument>

class EditorCommands : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    Q_INVOKABLE void commitInput() { QGuiApplication::inputMethod()->commit(); }

    // Replace the selection as one native undo operation.
    Q_INVOKABLE void replace(QQuickTextDocument *document, int start, int end,
                             const QString &text)
    {
        QTextCursor cursor(document->textDocument());
        cursor.setPosition(start);
        cursor.setPosition(end, QTextCursor::KeepAnchor);
        cursor.beginEditBlock();
        cursor.insertText(text);
        cursor.endEditBlock();
    }
};
