#include "EntryStore.h"

#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSaveFile>
#include <QSet>
#include <QStringDecoder>
#include <yaml.h>

namespace {
QByteArray quoted(const QString &value)
{
    const auto array = QJsonDocument(QJsonArray{value}).toJson(QJsonDocument::Compact);
    return array.mid(1, array.size() - 2);
}

QString scalar(const yaml_node_t *node)
{
    return QString::fromUtf8(reinterpret_cast<const char *>(node->data.scalar.value),
                             node->data.scalar.length);
}

struct Scalar {
    qsizetype start = -1;
    qsizetype length = 0;
};

struct Header {
    Entry entry;
    qsizetype bodyStart = 0;
    Scalar id;
    Scalar title;
    Scalar date;
    qsizetype closingDelimiter = 0;
};

// Preserve the original YAML, including comments and unknown fields. Only the
// scalar fields being edited are replaced. Copies also need a new ID.
bool readFields(yaml_document_t &yaml, Header &doc)
{
    const auto root = yaml_document_get_root_node(&yaml);
    if (!root || root->type != YAML_MAPPING_NODE || root->data.mapping.style != YAML_BLOCK_MAPPING_STYLE)
        return false;
    QSet<QString> keys;
    for (auto p = root->data.mapping.pairs.start; p != root->data.mapping.pairs.top; ++p) {
        auto key = yaml_document_get_node(&yaml, p->key);
        auto value = yaml_document_get_node(&yaml, p->value);
        if (key->type != YAML_SCALAR_NODE || keys.contains(scalar(key)))
            return false;
        const auto name = scalar(key);
        keys.insert(name);
        if (name != "title" && name != "id" && name != "created" && name != "journal_date")
            continue;
        if (value->type != YAML_SCALAR_NODE || value->start_mark.index < key->end_mark.index)
            return false;
        if (name == "title" || name == "journal_date") {
            if (key->start_mark.line != value->start_mark.line ||
                value->start_mark.line != value->end_mark.line || key->start_mark.column != 0)
                return false;
            auto &field = name == "title" ? doc.title : doc.date;
            field.start = value->start_mark.index;
            field.length = value->end_mark.index - value->start_mark.index;
            if (name == "title") {
                doc.entry.title = scalar(value);
            } else {
                doc.entry.journalDate = QDate::fromString(scalar(value), Qt::ISODate);
                if (!doc.entry.journalDate.isValid())
                    return false;
            }
        } else if (name == "id") {
            doc.entry.id = QUuid(scalar(value));
            doc.id.start = value->start_mark.index;
            doc.id.length = value->end_mark.index - value->start_mark.index;
        } else {
            doc.entry.created = QDateTime::fromString(scalar(value), Qt::ISODateWithMs);
        }
    }
    return !doc.entry.id.isNull() && doc.entry.created.isValid() && doc.title.start >= 0
        && !doc.entry.title.contains(QChar::Null) && !doc.entry.title.contains('\n')
        && !doc.entry.title.contains('\r');
}

QString parseHeader(const QByteArray &bytes, Header &doc)
{
    if (!bytes.isValidUtf8() || bytes.contains('\0'))
        return "Invalid UTF-8.";

    const auto bom = bytes.startsWith("\xef\xbb\xbf") ? 3 : 0;
    const auto start = bytes.indexOf('\n') + 1;
    if (!start || bytes.mid(bom, start - bom).trimmed() != "---")
        return "Missing YAML front matter.";

    qsizetype end = start;
    while (end < bytes.size()) {
        const auto newline = bytes.indexOf('\n', end);
        const auto next = newline < 0 ? bytes.size() : newline + 1;
        if (bytes.at(end) == '-' && bytes.mid(end, next - end).trimmed() == "---") {
            doc.closingDelimiter = end;
            doc.bodyStart = next;
            break;
        }
        end = next;
    }
    if (!doc.bodyStart)
        return "Missing YAML closing delimiter.";
    const auto header = bytes.mid(start, end - start);
    yaml_parser_t parser;
    if (!yaml_parser_initialize(&parser))
        return "Cannot initialise YAML parser.";
    yaml_parser_set_input_string(&parser, reinterpret_cast<const unsigned char *>(header.constData()),
                                 header.size());
    yaml_document_t yaml;
    bool valid = false;
    if (yaml_parser_load(&parser, &yaml)) {
        valid = readFields(yaml, doc);
        yaml_document_delete(&yaml);
        if (valid) {
            valid = yaml_parser_load(&parser, &yaml);
            if (valid) {
                valid = !yaml_document_get_root_node(&yaml);
                yaml_document_delete(&yaml);
            }
        }
    }
    yaml_parser_delete(&parser);
    if (!valid)
        return "Invalid or unsupported YAML metadata.";

    // LibYAML marks count code points. Convert to byte offsets for exact edits.
    const auto chars = QString::fromUtf8(header).toStdU32String();
    for (auto *field : {&doc.id, &doc.title, &doc.date}) {
        if (field->start < 0)
            continue;
        if (size_t(field->start + field->length) > chars.size())
            return "Invalid metadata position.";
        const auto begin = chars.data() + field->start;
        field->length = QString::fromUcs4(begin, field->length).toUtf8().size();
        field->start = start + QString::fromUcs4(chars.data(), field->start).toUtf8().size();
    }
    return {};
}

QByteArray newHeader(Entry &entry)
{
    entry.id = QUuid::createUuid();
    entry.created = QDateTime::currentDateTimeUtc();
    entry.fileName = entry.id.toString(QUuid::WithoutBraces) + ".md";
    QByteArray bytes = "---\nid: " + quoted(entry.id.toString(QUuid::WithoutBraces))
        + "\ntitle: " + quoted(entry.title) + "\ncreated: "
        + quoted(entry.created.toString(Qt::ISODateWithMs)) + "\n";
    if (entry.journalDate.isValid())
        bytes += "journal_date: " + quoted(entry.journalDate.toString(Qt::ISODate)) + "\n";
    return bytes + "---\n";
}

QString normalized(QString text)
{
    return text.replace("\r\n", "\n");
}

QString decodeBody(const QByteArray &bytes, qsizetype start)
{
    QStringDecoder decode(QStringDecoder::Utf8, QStringConverter::Flag::ConvertInitialBom);
    return decode(QByteArrayView(bytes).sliced(start));
}

QString checkOriginal(const QString &path, const QByteArray &expected)
{
    QFile file(path);
    const QFileInfo info(path);
    if (expected.isEmpty() && !info.exists() && !info.isSymLink())
        return {};
    if (expected.isEmpty() || !info.isFile() || info.isSymLink() || !file.open(QIODevice::ReadOnly)
        || file.readAll() != expected || file.error() != QFileDevice::NoError)
        return "Entry changed, missing or unreadable. Save a copy to keep your edits.";
    return {};
}

bool safeFolder(const QString &path)
{
    const QFileInfo info(path);
    return info.isDir() && !info.isSymLink() && info.canonicalFilePath() == info.absoluteFilePath();
}
}

QString EntryDocument::markdown() const
{
    if (original.isEmpty())
        return text;

    // The editor represents line endings as LF. Keep untouched files byte-exact
    // and continue the existing line-ending convention when the body changes.
    const auto saved = decodeBody(original, bodyStart);
    auto edited = normalized(text);
    if (normalized(saved) == edited)
        return saved;
    const auto firstBreak = original.indexOf('\n', bodyStart);
    const auto line = firstBreak < 0 ? original.indexOf('\n') : firstBreak;
    if (line > 0 && original.at(line - 1) == '\r')
        edited.replace("\n", "\r\n");
    return edited;
}

QString EntryStore::load(const QString &path, EntryDocument &document, bool *generateMissing)
{
    QFile file(path);
    const QFileInfo info(file);
    if (!safeFolder(info.absolutePath()) || info.isSymLink() || !info.isFile())
        return "Unsafe or missing entry.";
    if (!file.open(QIODevice::ReadOnly))
        return file.errorString();
    EntryDocument doc;
    doc.original = file.readAll();
    if (file.error() != QFileDevice::NoError)
        return file.errorString();
    if (generateMissing) {
        auto first = doc.original.left(doc.original.indexOf('\n'));
        if (first.startsWith("\xef\xbb\xbf"))
            first.remove(0, 3);
        *generateMissing = first.trimmed() != "---";
        if (*generateMissing) {
            doc.entry.title = info.completeBaseName();
            doc.entry.journalDate = QDate::currentDate();
            doc.original.prepend(newHeader(doc.entry));
        }
    }
    Header header;
    if (auto error = parseHeader(doc.original, header); !error.isEmpty())
        return error;
    doc.entry = header.entry;
    doc.entry.fileName = info.fileName();
    doc.bodyStart = header.bodyStart;
    doc.text = normalized(decodeBody(doc.original, doc.bodyStart));
    document = doc;
    return {};
}

QString EntryStore::save(const QString &folder, EntryDocument &document, bool asCopy)
{
    if (!safeFolder(folder))
        return "Entry folder unavailable.";
    if (!document.text.isValidUtf16() || !document.entry.title.isValidUtf16())
        return "Invalid Unicode in the entry.";

    auto entry = document.entry;
    QByteArray bytes;
    if (document.original.isEmpty()) {
        bytes = newHeader(entry) + document.text.toUtf8();
    } else {
        Header old;
        if (auto error = parseHeader(document.original, old); !error.isEmpty())
            return error;
        if (old.bodyStart != document.bodyStart)
            return "Entry header changed. No file was written.";
        bytes = document.original.left(old.bodyStart);
        if (!document.text.isEmpty() && !bytes.endsWith('\n'))
            bytes.append('\n');
        bytes.append(document.markdown().toUtf8());
        // Apply edits from the end of the header so earlier offsets stay valid.
        if (entry.journalDate != old.entry.journalDate && old.date.start < 0) {
            const auto newline = bytes.at(old.closingDelimiter - 2) == '\r' ? "\r\n" : "\n";
            bytes.insert(old.closingDelimiter, "journal_date: "
                         + quoted(entry.journalDate.toString(Qt::ISODate)) + newline);
        }
        const bool dateLast = old.date.start > old.title.start;
        for (bool date : {dateLast, !dateLast}) {
            const auto field = date ? old.date : old.title;
            const auto value = date ? entry.journalDate.toString(Qt::ISODate) : entry.title;
            const auto previous = date ? old.entry.journalDate.toString(Qt::ISODate) : old.entry.title;
            if (field.start < 0 || value == previous)
                continue;
            if (bytes.at(field.start) == '&' || bytes.at(field.start) == '!')
                return "Unsupported metadata syntax. Save a copy instead.";
            auto replacement = quoted(value);
            if (!field.length)
                replacement.prepend(' ');
            bytes.replace(field.start, field.length, replacement);
        }
    }

    if (asCopy && !document.original.isEmpty()) {
        Header copy;
        if (auto error = parseHeader(bytes, copy); !error.isEmpty())
            return error;
        if (bytes.at(copy.id.start) == '&' || bytes.at(copy.id.start) == '!')
            return "Cannot safely copy an entry with an anchored or tagged ID.";
        entry.id = QUuid::createUuid();
        entry.fileName = entry.id.toString(QUuid::WithoutBraces) + ".md";
        bytes.replace(copy.id.start, copy.id.length, quoted(entry.id.toString(QUuid::WithoutBraces)));
    }
    Header check;
    if (auto error = parseHeader(bytes, check); !error.isEmpty())
        return error;
    if (check.entry.title != entry.title || check.entry.id != entry.id
        || check.entry.created != entry.created || check.entry.journalDate != entry.journalDate
        || normalized(decodeBody(bytes, check.bodyStart)) != normalized(document.text))
        return "Entry did not round-trip safely. No file was written.";
    if (entry.fileName != QFileInfo(entry.fileName).fileName())
        return "Invalid entry filename.";

    const auto path = QDir(folder).filePath(entry.fileName);
    if (QFileInfo(path).isSymLink())
        return "Cannot save through a symbolic link.";
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size())
        return file.errorString();
    if (auto error = checkOriginal(path, asCopy ? QByteArray() : document.original); !error.isEmpty())
        return error;
    if (!file.commit())
        return file.errorString();
    document.bodyStart = check.bodyStart;
    document.entry = entry;
    document.original = bytes;
    return {};
}

QString EntryStore::move(const QString &from, const QString &to, const EntryDocument &doc)
{
    if (doc.original.isEmpty() || doc.entry.fileName != QFileInfo(doc.entry.fileName).fileName())
        return "Invalid entry source.";
    if (!safeFolder(from) || !safeFolder(to))
        return "Entry folder unavailable.";
    const auto source = QDir(from).filePath(doc.entry.fileName);
    const auto target = QDir(to).filePath(doc.entry.fileName);
    if (auto error = checkOriginal(source, doc.original); !error.isEmpty())
        return error;
    QFile file(source);
    if (QFileInfo(target).isSymLink() || QFileInfo::exists(target))
        return "A file with this name already exists at the destination. Neither file was moved.";
    if (!file.rename(target))
        return "Cannot move the entry. " + file.errorString();
    return {};
}
