#pragma once

#include <QQuickTextDocument>
#include <QSyntaxHighlighter>
#include <QTextBlock>
#include <QTimer>

class LiveMarkdown : public QSyntaxHighlighter
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QColor muted MEMBER m_muted NOTIFY styleChanged)
    Q_PROPERTY(QColor codeBackground MEMBER m_codeBackground NOTIFY styleChanged)
    Q_PROPERTY(QString mono MEMBER m_mono NOTIFY styleChanged)
    Q_PROPERTY(int caret READ caret WRITE setCaret NOTIFY caretChanged)
    Q_PROPERTY(QVariantList imageLines READ imageLines NOTIFY imageLinesChanged)

public:
    explicit LiveMarkdown(QObject *parent = nullptr);
    Q_INVOKABLE void attach(QQuickTextDocument *target);
    Q_INVOKABLE QString source() const;
    const QVariantList &imageLines() const { return m_imageLines; }
    Q_INVOKABLE void setImageHeight(int position, const QString &path, int height);
    int caret() const { return m_caret; }
    void setCaret(int position);

signals:
    void sourceEdited(const QString &text);
    void styleChanged();
    void caretChanged();
    void imageLinesChanged();

protected:
    void highlightBlock(const QString &text) override;

private:
    void updateActiveBlock();
    void apply(int start, int end, const QTextCharFormat &style);
    void marker(int start, int end);
    void updateImageLines();

    int m_caret = -1;
    QTextBlock m_active;
    QColor m_muted;
    QColor m_codeBackground;
    QString m_mono;
    QTimer m_layoutTimer;
    QVariantList m_imageLines;
};
