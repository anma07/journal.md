#include "LiveMarkdown.h"

#include <QAbstractTextDocumentLayout>
#include <QFontMetricsF>
#include <QRegularExpression>
#include <cmark.h>
#include <memory>

namespace {
struct ImageLine : QTextBlockUserData
{
    QString path;
    int height = 0;
};

// CommonMark uses one-based UTF-8 byte columns. QTextLayout uses UTF-16 offsets.
QList<int> textOffsets(const QByteArray &bytes)
{
    QList<int> offsets(bytes.size() + 1);
    int position = 0;
    for (qsizetype i = 0; i < bytes.size(); ++i) {
        offsets[i] = position;
        const auto byte = static_cast<unsigned char>(bytes[i]);
        if ((byte & 0xc0) != 0x80)
            position += byte >= 0xf0 ? 2 : 1;
    }
    offsets.last() = position;
    return offsets;
}
}

LiveMarkdown::LiveMarkdown(QObject *parent) : QSyntaxHighlighter(parent)
{
    connect(this, &LiveMarkdown::styleChanged, this, &LiveMarkdown::rehighlight);
    // Wait until Qt has finished laying out all affected blocks.
    m_layoutTimer.setSingleShot(true);
    connect(&m_layoutTimer, &QTimer::timeout, this, &LiveMarkdown::updateImageLines);
}

void LiveMarkdown::attach(QQuickTextDocument *target)
{
    if (document()) {
        disconnect(document(), nullptr, this, nullptr);
        disconnect(document(), nullptr, &m_layoutTimer, nullptr);
        disconnect(document()->documentLayout(), nullptr, &m_layoutTimer, nullptr);
    }
    m_active = {};
    setDocument(target ? target->textDocument() : nullptr);
    if (!document())
        return;
    // The base highlighter also emits layout changes during destruction.
    connect(document()->documentLayout(), &QAbstractTextDocumentLayout::documentSizeChanged,
            &m_layoutTimer, qOverload<>(&QTimer::start));
    connect(document(), &QTextDocument::contentsChanged, &m_layoutTimer, qOverload<>(&QTimer::start));
    // QML TextEdit also emits textChanged for layout-only highlighting.
    connect(document(), &QTextDocument::contentsChange, this, [this](int, int removed, int added) {
        if (removed || added)
            emit sourceEdited(source());
    });
    updateActiveBlock();
}

void LiveMarkdown::updateImageLines()
{
    if (!document())
        return;
    QVariantList lines;
    for (auto block = document()->begin(); block.isValid(); block = block.next()) {
        const auto *image = static_cast<ImageLine *>(block.userData());
        if (!image)
            continue;
        const auto rect = document()->documentLayout()->blockBoundingRect(block);
        lines.append(QVariantMap{{"position", block.position()}, {"path", image->path},
                                 {"rect", rect}, {"height", image->height},
                                 {"visible", block != m_active && image->height > 0}});
    }
    if (lines != m_imageLines) {
        m_imageLines = lines;
        emit imageLinesChanged();
    }
}

void LiveMarkdown::setImageHeight(int position, const QString &path, int height)
{
    if (!document())
        return;
    const auto block = document()->findBlock(position);
    if (!block.isValid() || block.position() != position)
        return;
    auto *image = static_cast<ImageLine *>(block.userData());
    if (!image || image->path != path || image->height == height)
        return;
    image->height = height;
    rehighlightBlock(block);
}

QString LiveMarkdown::source() const
{
    // toPlainText() also converts nonbreaking spaces into ordinary spaces.
    if (!document())
        return {};
    return document()->toRawText().replace(QChar::ParagraphSeparator, '\n');
}

void LiveMarkdown::setCaret(int position)
{
    if (position == m_caret)
        return;
    m_caret = position;
    updateActiveBlock();
    emit caretChanged();
}

void LiveMarkdown::updateActiveBlock()
{
    if (!document())
        return;
    const auto next = m_caret < 0 ? QTextBlock() : document()->findBlock(m_caret);
    if (next == m_active)
        return;
    const auto previous = m_active;
    m_active = next;
    if (previous.isValid())
        rehighlightBlock(previous);
    if (next.isValid())
        rehighlightBlock(next);
}

// Merge overlapping styles, for example an italic phrase inside a heading.
void LiveMarkdown::apply(int start, int end, const QTextCharFormat &style)
{
    for (int i = start; i < end; ++i) {
        auto combined = format(i);
        combined.merge(style);
        setFormat(i, 1, combined);
    }
}

void LiveMarkdown::marker(int start, int end)
{
    if (end <= start)
        return;
    QTextCharFormat style;
    if (currentBlock() == m_active) {
        style.setForeground(m_muted);
    } else {
        // Collapse syntax visually without removing any characters from the document.
        style.setForeground(Qt::transparent);
        style.setProperty(QTextFormat::FontPixelSize, 1);
        style.setFontLetterSpacing(1);
    }
    setFormat(start, end - start, style);
}

void LiveMarkdown::highlightBlock(const QString &text)
{
    auto *image = static_cast<ImageLine *>(currentBlockUserData());
    const auto previousPath = image ? image->path : QString();
    const int previousHeight = image ? image->height : 0;
    if (image)
        setCurrentBlockUserData(nullptr);
    QTextCharFormat code;
    code.setFontFamilies({m_mono});
    code.setBackground(m_codeBackground);
    const int size = document()->defaultFont().pixelSize();
    code.setProperty(QTextFormat::FontPixelSize, qMax(12, size - 3));

    // Positive and negative states track the length of backtick and tilde fences.
    static const QRegularExpression fence(R"(^ {0,3}(`{3,}|~{3,})(.*)$)");
    const auto match = fence.match(text);
    const int previous = previousBlockState();
    const int delimiter = match.captured(1).startsWith('~') ? -match.capturedLength(1)
                                                           : match.capturedLength(1);
    if (qAbs(previous) >= 3) {
        const bool closing = (previous > 0 ? delimiter >= previous : delimiter <= previous)
                             && match.captured(2).trimmed().isEmpty();
        setCurrentBlockState(closing ? 0 : previous);
        setFormat(0, text.size(), code);
        return;
    }
    if (match.hasMatch() && (delimiter < 0 || !match.captured(2).contains('`'))) {
        setCurrentBlockState(delimiter);
        setFormat(0, text.size(), code);
        return;
    }
    setCurrentBlockState(0);
    if (text.isEmpty())
        return;

    const auto bytes = text.toUtf8();
    std::unique_ptr<cmark_node, decltype(&cmark_node_free)> root(
        cmark_parse_document(bytes.constData(), bytes.size(), CMARK_OPT_DEFAULT), cmark_node_free);
    if (!root)
        return;
    const auto offsets = textOffsets(bytes);
    std::unique_ptr<cmark_iter, decltype(&cmark_iter_free)> it(cmark_iter_new(root.get()), cmark_iter_free);
    while (cmark_iter_next(it.get()) != CMARK_EVENT_DONE) {
        if (cmark_iter_get_event_type(it.get()) != CMARK_EVENT_ENTER)
            continue;
        auto node = cmark_iter_get_node(it.get());
        const int first = cmark_node_get_start_column(node) - 1;
        const int last = cmark_node_get_end_column(node);
        if (first < 0 || last <= first || last > bytes.size())
            continue;
        const int start = offsets[first];
        const int end = offsets[last];
        QTextCharFormat style;
        switch (cmark_node_get_type(node)) {
        case CMARK_NODE_IMAGE: {
            if (start != 0 || !QStringView(text).mid(end).trimmed().isEmpty())
                break;
            const auto path = QString::fromUtf8(cmark_node_get_url(node));
            if (path.isEmpty())
                break;
            auto *line = new ImageLine;
            line->path = path;
            line->height = path == previousPath ? previousHeight : 0;
            setCurrentBlockUserData(line);
            if (line->height && currentBlock() != m_active) {
                // Reserve a line for the QML image using layout-only formatting.
                // Changing paragraph margins would create a document undo step.
                marker(0, text.size());
                auto spacer = format(0);
                auto font = document()->defaultFont();
                font.setPixelSize(100);
                const int pixels = qCeil(100 * line->height / QFontMetricsF(font).height());
                spacer.setProperty(QTextFormat::FontPixelSize, pixels);
                setFormat(0, 1, spacer);
            }
            return;
        }
        case CMARK_NODE_HEADING: {
            const int level = cmark_node_get_heading_level(node);
            style.setFontWeight(QFont::Bold);
            style.setProperty(QTextFormat::FontPixelSize, size + qMax(0, 15 - 3 * level));
            apply(start, end, style);
            int prefix = start + level;
            while (prefix < end && text[prefix].isSpace())
                ++prefix;
            if (prefix < end)
                marker(start, prefix);
            break;
        }
        case CMARK_NODE_STRONG:
        case CMARK_NODE_EMPH: {
            const bool bold = cmark_node_get_type(node) == CMARK_NODE_STRONG;
            if (bold)
                style.setFontWeight(QFont::Bold);
            else
                style.setFontItalic(true);
            int left = bold ? 2 : 1;
            int right = left;
            // CommonMark reports the whole delimiter run, even when only
            // one side is shared with a parent, as in **bold and *both***.
            for (auto parent = cmark_node_parent(node); parent; parent = cmark_node_parent(parent)) {
                const auto type = cmark_node_get_type(parent);
                if (type != CMARK_NODE_EMPH && type != CMARK_NODE_STRONG)
                    break;
                if (cmark_node_get_start_column(parent) == first + 1)
                    left += type == CMARK_NODE_EMPH ? 1 : 2;
                if (cmark_node_get_end_column(parent) == last)
                    right += type == CMARK_NODE_EMPH ? 1 : 2;
            }
            if (end - start <= left + right)
                break;
            apply(start + left, end - right, style);
            marker(start, start + left);
            marker(end - right, end);
            break;
        }
        case CMARK_NODE_CODE: {
            apply(start, end, code);
            int ticks = 0;
            while (start > ticks && end + ticks < text.size()
                   && text[start - ticks - 1] == '`' && text[end + ticks] == '`')
                ++ticks;
            marker(start - ticks, start);
            marker(end, end + ticks);
            break;
        }
        case CMARK_NODE_CODE_BLOCK:
            setFormat(start, end - start, code);
            break;
        case CMARK_NODE_BLOCK_QUOTE:
            style.setFontItalic(true);
            style.setForeground(m_muted);
            apply(start, end, style);
            break;
        case CMARK_NODE_LINK: {
            style.setFontUnderline(true);
            apply(start, end, style);
            const auto label = cmark_node_last_child(node);
            const int labelEnd = label ? cmark_node_get_end_column(label) : 0;
            const int split = labelEnd > first && labelEnd < last
                                  ? QStringView(text).first(end).indexOf(u"](", offsets[labelEnd]) : -1;
            if (text[start] == '[' && split > start && text[end - 1] == ')') {
                marker(start, start + 1);
                marker(split, end);
            }
            break;
        }
        default:
            break;
        }
    }
}
