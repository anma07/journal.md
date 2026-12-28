#include "EntryStore.h"

#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSaveFile>
#include <QSet>
#include <yaml.h>

namespace {
QString quoted(const QString &value)
{
    const auto array = QJsonDocument(QJsonArray{value}).toJson(QJsonDocument::Compact);
    return QString::fromUtf8(array.mid(1, array.size() - 2));
}

QString scalar(const yaml_node_t *node)
{
    return QString::fromUtf8(reinterpret_cast<const char *>(node->data.scalar.value),
                             node->data.scalar.length);
}

// Preserve the original YAML, including comments and unknown fields. Only the
// single-line title scalar may be replaced, never a nested or aliased node.
bool parseHeader(yaml_document_t &yaml, EntryDocument &doc)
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
        if (name != "title" && name != "id" && name != "created")
            continue;
        if (value->type != YAML_SCALAR_NODE || value->start_mark.index < key->end_mark.index)
            return false;
        if (name == "title") {
            if (key->start_mark.line != value->start_mark.line ||
                value->start_mark.line != value->end_mark.line || key->start_mark.column != 0)
                return false;
            doc.titleLine = int(key->start_mark.line) + 1;
            doc.titleStart = int(value->start_mark.column);
            doc.titleLength = int(value->end_mark.column - value->start_mark.column);
            doc.originalTitle = doc.entry.title = scalar(value);
        } else if (name == "id") {
            doc.entry.id = QUuid(scalar(value));
        } else {
            doc.entry.created = QDateTime::fromString(scalar(value), Qt::ISODateWithMs);
        }
    }
    return !doc.entry.id.isNull() && doc.entry.created.isValid() && doc.titleLine >= 0;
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

QString EntryStore::load(const QString &path, EntryDocument &document)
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
    if (!doc.original.isValidUtf8() || doc.original.contains('\0'))
        return "Invalid UTF-8.";
    auto source = QString::fromUtf8(doc.original).replace("\r\n", "\n");
    const auto end = source.indexOf("\n---\n", 4);
    if (!source.startsWith("---\n") || end < 0)
        return "Missing YAML front matter.";
    const auto header = source.mid(4, end - 3).toUtf8();
    yaml_parser_t parser;
    if (!yaml_parser_initialize(&parser))
        return "Cannot initialise YAML parser.";
    yaml_parser_set_input_string(&parser, reinterpret_cast<const unsigned char *>(header.constData()),
                                 header.size());
    yaml_document_t yaml;
    bool valid = false;
    if (yaml_parser_load(&parser, &yaml)) {
        valid = parseHeader(yaml, doc);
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
    doc.entry.fileName = info.fileName();
    doc.text = source.mid(end + 5);
    document = doc;
    return {};
}

QString EntryStore::save(const QString &folder, EntryDocument &document)
{
    if (!safeFolder(folder))
        return "Entry folder unavailable.";
    auto doc = document;
    const auto &entry = doc.entry;
    QString header;
    bool crlf = false;
    if (doc.original.isEmpty()) {
        doc.entry.id = QUuid::createUuid();
        doc.entry.created = QDateTime::currentDateTimeUtc();
        doc.entry.fileName = entry.id.toString(QUuid::WithoutBraces) + ".md";
        doc.titleLine = 2;
        doc.originalTitle = entry.title;
        doc.titleStart = 7;
        doc.titleLength = quoted(entry.title).toUcs4().size();
        header = "---\nid: " + quoted(entry.id.toString(QUuid::WithoutBraces))
            + "\ntitle: " + quoted(entry.title) + "\ncreated: "
            + quoted(entry.created.toString(Qt::ISODateWithMs)) + "\n---\n";
    } else {
        crlf = doc.original.startsWith("---\r\n");
        auto source = QString::fromUtf8(doc.original).replace("\r\n", "\n");
        auto lines = source.left(source.indexOf("\n---\n", 4) + 5).split('\n');
        if (entry.title != doc.originalTitle) {
            // LibYAML columns count Unicode code points, not UTF-16 units.
            if (doc.titleLine >= lines.size() - 2)
                return "Unsupported title syntax. Save a copy instead.";
            auto line = lines.at(doc.titleLine).toStdU32String();
            if (doc.titleStart + doc.titleLength > line.size()
                || line.substr(doc.titleStart, 1) == U"&" || line.substr(doc.titleStart, 1) == U"!")
                return "Unsupported title syntax. Save a copy instead.";
            auto replacement = quoted(entry.title).toStdU32String();
            if (!doc.titleLength)
                replacement.insert(0, U" ");
            line.replace(doc.titleStart, doc.titleLength, replacement);
            lines[doc.titleLine] = QString::fromStdU32String(line);
            doc.titleLength = replacement.size();
            doc.originalTitle = entry.title;
        }
        header = lines.join('\n');
    }
    auto bytes = (header + doc.text).toUtf8();
    if (crlf)
        bytes.replace("\n", "\r\n");
    const auto path = QDir(folder).filePath(entry.fileName);
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size())
        return file.errorString();
    if (auto error = checkOriginal(path, doc.original); !error.isEmpty())
        return error;
    if (!file.commit())
        return file.errorString();
    doc.original = bytes;
    document = doc;
    return {};
}

QString EntryStore::move(const QString &from, const QString &to, const EntryDocument &doc)
{
    if (!safeFolder(from) || !safeFolder(to))
        return "Entry folder unavailable.";
    const auto source = QDir(from).filePath(doc.entry.fileName);
    const auto target = QDir(to).filePath(doc.entry.fileName);
    if (auto error = checkOriginal(source, doc.original); !error.isEmpty())
        return error;
    QFile file(source);
    if (QFileInfo(target).isSymLink() || !file.rename(target))
        return "Cannot move the entry. Check permissions and destination filename.";
    return {};
}
