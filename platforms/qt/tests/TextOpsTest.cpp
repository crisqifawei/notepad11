#include "TextOps.h"

#include <QtTest>

class TextOpsTest : public QObject
{
    Q_OBJECT

private slots:
    void detectsBomEncodings()
    {
        QString enc;
        QCOMPARE(TextOps::decodeAuto(QByteArrayLiteral("\xEF\xBB\xBF" "abc"), &enc), QStringLiteral("abc"));
        QCOMPARE(enc, TextOps::kUtf8Bom);
        QCOMPARE(TextOps::decodeAuto(QByteArrayLiteral("\xFF\xFE" "a\0b\0"), &enc), QStringLiteral("ab"));
        QCOMPARE(enc, TextOps::kUtf16LE);
        QCOMPARE(TextOps::decodeAuto(QByteArrayLiteral("\xFE\xFF" "\0a\0b"), &enc), QStringLiteral("ab"));
        QCOMPARE(enc, TextOps::kUtf16BE);
    }

    void detectsUtf8AndFallsBackToAnsi()
    {
        QString enc;
        QCOMPARE(TextOps::decodeAuto(QStringLiteral("中文").toUtf8(), &enc), QStringLiteral("中文"));
        QCOMPARE(enc, TextOps::kUtf8);
        TextOps::decodeAuto(QByteArrayLiteral("\xC4\xE3\xBA\xC3"), &enc); // GBK "你好"，非法 UTF-8
        QCOMPARE(enc, TextOps::kAnsi);
    }

    void encodeRoundTripsWithBom()
    {
        const QString text = QStringLiteral("héllo 中文");
        for (const QString &enc : { TextOps::kUtf8, TextOps::kUtf8Bom, TextOps::kUtf16LE, TextOps::kUtf16BE }) {
            QByteArray bytes;
            QVERIFY(TextOps::encode(text, enc, &bytes));
            QString detected;
            QCOMPARE(TextOps::decodeAuto(bytes, &detected), text);
            QCOMPARE(detected, enc);
        }
    }

    void encodeRejectsUnmappableCharacters()
    {
        if (!TextOps::availableEncodings().contains(QStringLiteral("windows-1252")))
            QSKIP("windows-1252 not available in this Qt build");
        QByteArray bytes;
        QVERIFY(TextOps::encode(QStringLiteral("cafe"), QStringLiteral("windows-1252"), &bytes));
        QVERIFY(!TextOps::encode(QStringLiteral("中"), QStringLiteral("windows-1252"), &bytes));
    }

    void gb18030RoundTrip()
    {
        if (!TextOps::availableEncodings().contains(QStringLiteral("GB18030")))
            QSKIP("GB18030 not available in this Qt build");
        QByteArray bytes;
        QVERIFY(TextOps::encode(QStringLiteral("你好"), QStringLiteral("GB18030"), &bytes));
        QCOMPARE(bytes, QByteArrayLiteral("\xC4\xE3\xBA\xC3"));
        QString text;
        QVERIFY(TextOps::decodeAs(bytes, QStringLiteral("GB18030"), &text));
        QCOMPARE(text, QStringLiteral("你好"));
    }

    void caseConversions()
    {
        QCOMPARE(TextOps::invertCase(QStringLiteral("aBc1")), QStringLiteral("AbC1"));
        QCOMPARE(TextOps::titleCase(QStringLiteral("hELLO wORLD, don't")), QStringLiteral("Hello World, Don't"));
        QCOMPARE(TextOps::sentenceCase(QStringLiteral("hELLO. wORLD! ok")), QStringLiteral("Hello. World! Ok"));
    }

    void lineOperations()
    {
        const QString eol = QStringLiteral("\n");
        QCOMPARE(TextOps::sortLines(QStringLiteral("b\nA\na"), eol, false), QStringLiteral("A\na\nb"));
        QCOMPARE(TextOps::sortLines(QStringLiteral("a\nc\nb"), eol, true), QStringLiteral("c\nb\na"));
        QCOMPARE(TextOps::removeDuplicateLines(QStringLiteral("a\nb\na\nb\nc"), eol), QStringLiteral("a\nb\nc"));
        QCOMPARE(TextOps::removeEmptyLines(QStringLiteral("a\n\n  \nb"), eol), QStringLiteral("a\nb"));
        QCOMPARE(TextOps::trimTrailingBlanks(QStringLiteral("a  \nb\t"), eol), QStringLiteral("a\nb"));
        QCOMPARE(TextOps::sortLines(QStringLiteral("b\r\na"), QStringLiteral("\r\n"), false), QStringLiteral("a\r\nb"));
    }

    void toggleLineComment()
    {
        const QString eol = QStringLiteral("\n");
        const QString src = QStringLiteral("  a\n\n    b");
        const QString commented = TextOps::toggleLineComment(src, eol, QStringLiteral("// "));
        QCOMPARE(commented, QStringLiteral("  // a\n\n  //   b"));
        QCOMPARE(TextOps::toggleLineComment(commented, eol, QStringLiteral("// ")), src);
        QCOMPARE(TextOps::toggleLineComment(QStringLiteral("//x"), eol, QStringLiteral("// ")), QStringLiteral("x"));
    }

    void tabs()
    {
        const QString eol = QStringLiteral("\n");
        QCOMPARE(TextOps::untabify(QStringLiteral("a\tb\n\tc"), eol, 4), QStringLiteral("a   b\n    c"));
        QCOMPARE(TextOps::tabifyIndent(QStringLiteral("      x"), eol, 4), QStringLiteral("\t  x"));
    }

    void base64AndUrl()
    {
        QCOMPARE(TextOps::base64Encode(QStringLiteral("hello")), QStringLiteral("aGVsbG8="));
        QString out;
        QVERIFY(TextOps::base64Decode(QStringLiteral("aGVs\nbG8="), &out));
        QCOMPARE(out, QStringLiteral("hello"));
        QVERIFY(!TextOps::base64Decode(QStringLiteral("@@@"), &out));
        QCOMPARE(TextOps::urlEncode(QStringLiteral("a b/中")), QStringLiteral("a%20b%2F%E4%B8%AD"));
        QCOMPARE(TextOps::urlDecode(QStringLiteral("a%20b%2F%E4%B8%AD")), QStringLiteral("a b/中"));
    }
};

QTEST_APPLESS_MAIN(TextOpsTest)
#include "TextOpsTest.moc"
