#pragma once

#include <QByteArray>
#include <QString>
#include <QStringList>

// 与 UI 无关的纯文本变换与编码转换，便于单元测试 (tests/TextOpsTest.cpp)。
namespace TextOps {

// 编码标识，同时用作状态栏显示文本。
inline const QString kUtf8 = QStringLiteral("UTF-8");
inline const QString kUtf8Bom = QStringLiteral("UTF-8 BOM");
inline const QString kUtf16LE = QStringLiteral("UTF-16 LE BOM");
inline const QString kUtf16BE = QStringLiteral("UTF-16 BE BOM");
inline const QString kAnsi = QStringLiteral("ANSI");

// 当前 Qt 构建可用的编码 (Unicode 系列 + ANSI + ICU 提供的常用代码页)。
QStringList availableEncodings();

// 自动识别: BOM -> UTF-8/16; 合法 UTF-8 -> UTF-8; 否则按系统 ANSI 代码页。
QString decodeAuto(const QByteArray &data, QString *encodingOut);

// 按指定编码解码 (会跳过与之匹配的 BOM)。不支持的编码返回 false。
bool decodeAs(const QByteArray &data, const QString &encoding, QString *out);

// 按指定编码编码 (带 BOM 的编码会写入 BOM)。存在无法表示的字符时返回 false。
bool encode(const QString &text, const QString &encoding, QByteArray *out);

QString toUpper(const QString &text);
QString toLower(const QString &text);
QString invertCase(const QString &text);
QString titleCase(const QString &text);
QString sentenceCase(const QString &text);

// 行操作: text 为完整行 (不含末尾换行)，eol 为文档换行符。
QString sortLines(const QString &text, const QString &eol, bool descending);
QString removeDuplicateLines(const QString &text, const QString &eol);
QString removeEmptyLines(const QString &text, const QString &eol);
QString trimTrailingBlanks(const QString &text, const QString &eol);
QString toggleLineComment(const QString &text, const QString &eol, const QString &prefix);
QString tabifyIndent(const QString &text, const QString &eol, int tabWidth);
QString untabify(const QString &text, const QString &eol, int tabWidth);

QString base64Encode(const QString &text);
bool base64Decode(const QString &text, QString *out);
QString urlEncode(const QString &text);
QString urlDecode(const QString &text);

} // namespace TextOps
