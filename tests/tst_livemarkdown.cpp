#include "editor/LiveMarkdown.h"

#include <QQmlComponent>
#include <QQmlEngine>
#include <QTextCursor>
#include <QTextLayout>
#include <QtTest>

class LiveMarkdownTests : public QObject
{
    Q_OBJECT

    QTextDocument document;
    LiveMarkdown highlighter;

    QTextCharFormat formatAt(int position) const
    {
        const auto block = document.findBlock(position);
        const int offset = position - block.position();
        for (const auto &range : block.layout()->formats()) {
            if (offset >= range.start && offset < range.start + range.length)
                return range.format;
        }
        return {};
    }

private slots:
    void initTestCase()
    {
        QFont font;
        font.setPixelSize(21);
        document.setDefaultFont(font);
        document.documentLayout();
        highlighter.setProperty("muted", QColor(Qt::gray));
        highlighter.setProperty("mono", "monospace");
        highlighter.setProperty("codeBackground", QColor(Qt::lightGray));
        highlighter.setDocument(&document);
    }

    void init()
    {
        highlighter.setCaret(-1);
        document.clear();
    }

    void typography()
    {
        const QString source = "## Café 🌿 *notes*\n**bold and *both*** and ***also*** with [a link](file.md)";
        document.setPlainText(source);
        const auto heading = formatAt(source.indexOf("notes"));
        QVERIFY(heading.intProperty(QTextFormat::FontPixelSize) > 21);
        QCOMPARE(heading.fontWeight(), QFont::Bold);
        QVERIFY(heading.fontItalic());
        QVERIFY(!formatAt(source.indexOf("bold")).fontItalic());
        for (const auto &word : {"both", "also"}) {
            const auto both = formatAt(source.indexOf(word));
            QCOMPARE(both.fontWeight(), QFont::Bold);
            QVERIFY(both.fontItalic());
        }
        QVERIFY(formatAt(source.indexOf("a link")).fontUnderline());
        QCOMPARE(formatAt(source.indexOf("file.md")).foreground().color(), QColor(Qt::transparent));
        QCOMPARE(document.toPlainText(), source);
    }

    void movingCaretOnlyChangesPresentation()
    {
        const QString source = "# Title\n**new**";
        document.setPlainText(source);
        const int second = source.indexOf("**");
        highlighter.setCaret(2);
        QCOMPARE(formatAt(0).foreground().color(), QColor(Qt::gray));
        QCOMPARE(formatAt(second).foreground().color(), QColor(Qt::transparent));
        highlighter.setCaret(second + 3);
        QCOMPARE(formatAt(0).foreground().color(), QColor(Qt::transparent));
        QCOMPARE(formatAt(second).foreground().color(), QColor(Qt::gray));
        highlighter.setCaret(-1);
        QCOMPARE(formatAt(second).foreground().color(), QColor(Qt::transparent));
        QCOMPARE(document.toPlainText(), source);
        QVERIFY(!document.isUndoAvailable());
    }

    void editUndoRedo()
    {
        document.setPlainText("**word");
        QVERIFY(formatAt(2).fontWeight() != QFont::Bold);
        QTextCursor cursor(&document);
        cursor.movePosition(QTextCursor::End);
        cursor.insertText("**");
        QCOMPARE(formatAt(2).fontWeight(), QFont::Bold);
        highlighter.setCaret(4);
        document.undo();
        QCOMPARE(document.toPlainText(), "**word");
        QVERIFY(formatAt(2).fontWeight() != QFont::Bold);
        document.redo();
        QCOMPARE(document.toPlainText(), "**word**");
        QCOMPARE(formatAt(2).fontWeight(), QFont::Bold);
    }

    void editorPreservesWhitespace()
    {
        QQmlEngine engine;
        QQmlComponent component(&engine);
        component.setData("import QtQuick\nTextEdit { textFormat: TextEdit.PlainText }", {});
        QScopedPointer<QObject> editor(component.create());
        QVERIFY2(editor, qPrintable(component.errorString()));
        auto target = editor->property("textDocument").value<QQuickTextDocument *>();
        QVERIFY(target);
        LiveMarkdown live;
        live.attach(target);
        const QString source = "**one**\nwith\u00a0space and *italic*";
        editor->setProperty("text", source);
        QSignalSpy edits(&live, &LiveMarkdown::sourceEdited);
        live.setCaret(0);
        live.setCaret(source.size());
        live.rehighlight();
        QCOMPARE(edits.size(), 0);
        QCOMPARE(live.source(), source);

        QTextCursor cursor(target->textDocument());
        cursor.movePosition(QTextCursor::End);
        cursor.insertText("!");
        QCOMPARE(edits.size(), 1);
        QCOMPARE(edits.first().first().toString(), source + "!");
        target->textDocument()->undo();
        QCOMPARE(edits.size(), 2);
        QCOMPARE(edits.last().first().toString(), source);
    }

    void imageLayoutPreservesSource()
    {
        QQmlEngine engine;
        QQmlComponent component(&engine);
        component.setData("import QtQuick\nTextEdit { width: 420; textFormat: TextEdit.PlainText }", {});
        QScopedPointer<QObject> editor(component.create());
        QVERIFY2(editor, qPrintable(component.errorString()));
        auto target = editor->property("textDocument").value<QQuickTextDocument *>();
        QVERIFY(target);
        LiveMarkdown live;
        live.attach(target);
        const QString path = "../attachments/sun.png";
        const QString link = "![Sun](" + path + ")";
        const QString source = "Before\n" + link + "\nAfter\n```\n" + link + "\n```\nText " + link;
        editor->setProperty("text", source);
        QSignalSpy edits(&live, &LiveMarkdown::sourceEdited);
        QTRY_COMPARE(live.imageLines().size(), 1);
        const auto line = [&] { return live.imageLines().first().toMap(); };
        QCOMPARE(line()["path"].toString(), path);
        QVERIFY(!line()["visible"].toBool());
        const int position = source.indexOf(link);
        live.setImageHeight(position, path, 200);
        QTRY_VERIFY(line()["visible"].toBool());
        QVERIFY(line()["rect"].toRectF().height() >= 195);
        live.setCaret(position + 3);
        QTRY_VERIFY(!line()["visible"].toBool());
        live.setCaret(0);
        QTRY_VERIFY(line()["visible"].toBool());
        QCOMPARE(live.source(), source);
        QVERIFY(edits.isEmpty());
        QVERIFY(!target->textDocument()->isUndoAvailable());

        QTextCursor cursor(target->textDocument());
        cursor.insertText("New\n");
        QTRY_COMPARE(line()["position"].toInt(), position + 4);
        target->textDocument()->undo();
        QTRY_COMPARE(line()["position"].toInt(), position);
        QCOMPARE(live.source(), source);
        editor->setProperty("text", "No image");
        QTRY_VERIFY(live.imageLines().isEmpty());
    }

    void literalContent()
    {
        const QString source = "\\*literal\\* `**inline**`\n~~~~\n# example\n~~~\n*still code*\n~~~~\n*italic*";
        document.setPlainText(source);
        QVERIFY(!formatAt(source.indexOf("literal")).fontItalic());
        for (const auto &word : {"inline", "example", "still code"}) {
            const auto code = formatAt(source.indexOf(word));
            QCOMPARE(code.background().color(), QColor(Qt::lightGray));
            QVERIFY(code.fontWeight() != QFont::Bold);
            QVERIFY(!code.fontItalic());
        }
        QVERIFY(formatAt(source.indexOf("italic")).fontItalic());
    }
};

QTEST_MAIN(LiveMarkdownTests)
#include "tst_livemarkdown.moc"
