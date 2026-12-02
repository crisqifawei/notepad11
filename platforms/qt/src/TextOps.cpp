#include "TextOps.h"

#include <QRegularExpression>
#include <QSet>
#include <QStringConverter>
#include <QUrl>

#include <algorithm>
#include <climits>

namespace TextOps {

namespace {

// ICU 提供的常用多字节代码页；仅在当前 Qt 构建支持时出现在菜单中。
const char *const kNamedEncodings[] = {
    "GB18030", "Big5", "Shift_JIS", "EUC-JP", "EUC-KR",
    "windows-1250", "windows-1251", "windows-1252", "ISO-8859-1", "KOI8-R",
};

QStringList splitLines(const QString &text)
{
    static const QRegularExpression re(QStringLiteral("\r\n|\r|\n"));
    return text.split(re);
}

int leadingWhitespace(const QString &line)
{
    int i = 0;
    while (i < line.size() && (line.at(i) == QLatin1Char(' ') || line.at(i) == QLatin1Char('\t')))
        ++i;
    return i;
}

bool isBlank(const QString &line)
{
    return leadingWhitespace(line) == line.size();
}

void stripBom(const QByteArray &data, const QByteArray &bom, QByteArray *rest)
{
    *rest = data.startsWith(bom) ? data.mid(bom.size()) : data;
}

bool decodeWith(QStringDecoder &decoder, const QByteArray &data, QString *out)
{
    if (!decoder.isValid())
        return false;
    *out = decoder.decode(data);
    return true;
}

} // namespace

QStringList availableEncodings()
{
    QStringList list{ kAnsi, kUtf8, kUtf8Bom, kUtf16LE, kUtf16BE };
    for (const char *name : kNamedEncodings) {
        if (QStringDecoder(name).isValid())
            list.append(QString::fromLatin1(name));
    }
    return list;
}

QString decodeAuto(const QByteArray &data, QString *encodingOut)
{
    QString text;
    if (data.startsWith(QByteArrayLiteral("\xEF\xBB\xBF"))) {
        *encodingOut = kUtf8Bom;
    } else if (data.startsWith(QByteArrayLiteral("\xFF\xFE"))) {
        *encodingOut = kUtf16LE;
    } else if (data.startsWith(QByteArrayLiteral("\xFE\xFF"))) {
        *encodingOut = kUtf16BE;
    } else {
        QStringDecoder utf8(QStringConverter::Utf8);
        text = utf8.decode(data);
        if (!utf8.hasError()) {
            *encodingOut = kUtf8;
            return text;
        }
        // 非法 UTF-8 时按系统 ANSI 代码页 (Windows 上即 CP_ACP，如 GBK) 读取，
        // 与原生版默认行为一致，避免中文文件被当作 Latin-1 乱码。
        *encodingOut = kAnsi;
    }
    decodeAs(data, *encodingOut, &text);
    return text;
}

bool decodeAs(const QByteArray &data, const QString &encoding, QString *out)
{
    QByteArray body;
    if (encoding == kUtf8 || encoding == kUtf8Bom) {
        stripBom(data, QByteArrayLiteral("\xEF\xBB\xBF"), &body);
        QStringDecoder dec(QStringConverter::Utf8);
        return decodeWith(dec, body, out);
    }
    if (encoding == kUtf16LE) {
        stripBom(data, QByteArrayLiteral("\xFF\xFE"), &body);
        QStringDecoder dec(QStringConverter::Utf16LE);
        return decodeWith(dec, body, out);
    }
    if (encoding == kUtf16BE) {
        stripBom(data, QByteArrayLiteral("\xFE\xFF"), &body);
        QStringDecoder dec(QStringConverter::Utf16BE);
        return decodeWith(dec, body, out);
    }
    if (encoding == kAnsi) {
        QStringDecoder dec(QStringConverter::System);
        return decodeWith(dec, data, out);
    }
    QStringDecoder dec(encoding.toLatin1().constData());
    return decodeWith(dec, data, out);
}

bool encode(const QString &text, const QString &encoding, QByteArray *out)
{
    out->clear();
    if (encoding == kUtf8 || encoding == kUtf8Bom) {
        if (encoding == kUtf8Bom)
            out->append("\xEF\xBB\xBF");
        out->append(text.toUtf8());
        return true;
    }
    if (encoding == kUtf16LE || encoding == kUtf16BE) {
        const bool le = encoding == kUtf16LE;
        out->append(le ? "\xFF\xFE" : "\xFE\xFF");
        QStringEncoder enc(le ? QStringConverter::Utf16LE : QStringConverter::Utf16BE);
        out->append(QByteArray(enc.encode(text)));
        return true;
    }

    QStringEncoder enc = encoding == kAnsi ? QStringEncoder(QStringConverter::System)
                                           : QStringEncoder(encoding.toLatin1().constData());
    if (!enc.isValid())
        return false;
    *out = enc.encode(text);
    if (enc.hasError())
        return false;
    // 部分后端对无法映射的字符静默替换为 '?'，回读比对确保无损。
    QString roundTrip;
    return decodeAs(*out, encoding, &roundTrip) && roundTrip == text;
}

QString toUpper(const QString &text) { return text.toUpper(); }
QString toLower(const QString &text) { return text.toLower(); }

QString invertCase(const QString &text)
{
    QString out = text;
    for (QChar &ch : out) {
        if (ch.isUpper())
            ch = ch.toLower();
        else if (ch.isLower())
            ch = ch.toUpper();
    }
    return out;
}

QString titleCase(const QString &text)
{
    QString out;
    out.reserve(text.size());
    bool wordStart = true;
    for (const QChar ch : text) {
        if (ch.isLetterOrNumber()) {
            out += wordStart ? ch.toUpper() : ch.toLower();
            wordStart = false;
        } else {
            out += ch;
            if (ch != QLatin1Char('\''))
                wordStart = true;
        }
    }
    return out;
}

QString sentenceCase(const QString &text)
{
    QString out;
    out.reserve(text.size());
    bool capitalize = true;
    for (const QChar ch : text) {
        if (ch.isLetter()) {
            out += capitalize ? ch.toUpper() : ch.toLower();
            capitalize = false;
        } else {
            out += ch;
            if (ch == QLatin1Char('.') || ch == QLatin1Char('!') || ch == QLatin1Char('?'))
                capitalize = true;
            else if (ch.isDigit())
                capitalize = false;
        }
    }
    return out;
}

QString sortLines(const QString &text, const QString &eol, bool descending)
{
    QStringList lines = splitLines(text);
    std::stable_sort(lines.begin(), lines.end(), [descending](const QString &a, const QString &b) {
        int c = QString::compare(a, b, Qt::CaseInsensitive);
        if (c == 0)
            c = QString::compare(a, b, Qt::CaseSensitive);
        return descending ? c > 0 : c < 0;
    });
    return lines.join(eol);
}

QString removeDuplicateLines(const QString &text, const QString &eol)
{
    QStringList out;
    QSet<QString> seen;
    for (const QString &line : splitLines(text)) {
        if (seen.contains(line))
            continue;
        seen.insert(line);
        out.append(line);
    }
    return out.join(eol);
}

QString removeEmptyLines(const QString &text, const QString &eol)
{
    QStringList out;
    for (const QString &line : splitLines(text)) {
        if (!isBlank(line))
            out.append(line);
    }
    return out.join(eol);
}

QString trimTrailingBlanks(const QString &text, const QString &eol)
{
    QStringList lines = splitLines(text);
    for (QString &line : lines) {
        int end = line.size();
        while (end > 0 && (line.at(end - 1) == QLatin1Char(' ') || line.at(end - 1) == QLatin1Char('\t')))
            --end;
        line.truncate(end);
    }
    return lines.join(eol);
}

QString toggleLineComment(const QString &text, const QString &eol, const QString &prefix)
{
    QStringList lines = splitLines(text);
    const QString bare = prefix.trimmed();
    if (bare.isEmpty())
        return text;

    bool allCommented = true;
    bool anyContent = false;
    int minIndent = INT_MAX;
    for (const QString &line : lines) {
        if (isBlank(line))
            continue;
        anyContent = true;
        const int indent = leadingWhitespace(line);
        minIndent = std::min(minIndent, indent);
        if (!QStringView(line).mid(indent).startsWith(bare))
            allCommented = false;
    }
    if (!anyContent)
        return text;

    for (QString &line : lines) {
        if (isBlank(line))
            continue;
        if (allCommented) {
            const int indent = leadingWhitespace(line);
            const int len = QStringView(line).mid(indent).startsWith(prefix) ? prefix.size() : bare.size();
            line.remove(indent, len);
        } else {
            line.insert(minIndent, prefix);
        }
    }
    return lines.join(eol);
}

QString tabifyIndent(const QString &text, const QString &eol, int tabWidth)
{
    if (tabWidth <= 0)
        return text;
    QStringList lines = splitLines(text);
    for (QString &line : lines) {
        const int ws = leadingWhitespace(line);
        int width = 0;
        for (int i = 0; i < ws; ++i)
            width = line.at(i) == QLatin1Char('\t') ? (width / tabWidth + 1) * tabWidth : width + 1;
        line.replace(0, ws, QString(width / tabWidth, QLatin1Char('\t')) + QString(width % tabWidth, QLatin1Char(' ')));
    }
    return lines.join(eol);
}

QString untabify(const QString &text, const QString &eol, int tabWidth)
{
    if (tabWidth <= 0)
        return text;
    QStringList lines = splitLines(text);
    for (QString &line : lines) {
        QString out;
        int col = 0;
        for (const QChar ch : line) {
            if (ch == QLatin1Char('\t')) {
                const int spaces = tabWidth - (col % tabWidth);
                out += QString(spaces, QLatin1Char(' '));
                col += spaces;
            } else {
                out += ch;
                ++col;
            }
        }
        line = out;
    }
    return lines.join(eol);
}

QString base64Encode(const QString &text)
{
    return QString::fromLatin1(text.toUtf8().toBase64());
}

bool base64Decode(const QString &text, QString *out)
{
    QString compact = text;
    static const QRegularExpression ws(QStringLiteral("\\s+"));
    compact.remove(ws);
    const auto result = QByteArray::fromBase64Encoding(compact.toLatin1(),
                                                       QByteArray::AbortOnBase64DecodingErrors);
    if (!result)
        return false;
    QStringDecoder utf8(QStringConverter::Utf8);
    const QString decoded = utf8.decode(*result);
    if (utf8.hasError())
        return false;
    *out = decoded;
    return true;
}

QString urlEncode(const QString &text)
{
    return QString::fromLatin1(QUrl::toPercentEncoding(text));
}

QString urlDecode(const QString &text)
{
    return QUrl::fromPercentEncoding(text.toUtf8());
}

} // namespace TextOps
