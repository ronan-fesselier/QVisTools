#include "JsonSyntaxHighlighter.h"

#include <QRegularExpression>

namespace qvistools
{
    JsonSyntaxHighlighter::JsonSyntaxHighlighter(QTextDocument* document)
        : QSyntaxHighlighter{ document }
    {
        m_keyFormat.setForeground(QColor{ 0x7f, 0xdb, 0xca });
        m_stringFormat.setForeground(QColor{ 0xec, 0xc4, 0x8d });
        m_numberFormat.setForeground(QColor{ 0xad, 0xdb, 0x67 });
        m_literalFormat.setForeground(QColor{ 0xc7, 0x92, 0xea });
        m_punctuationFormat.setForeground(QColor{ 0x5f, 0x7e, 0x97 });
    }

    void JsonSyntaxHighlighter::highlightBlock(const QString& text)
    {
        static const QRegularExpression keyPattern{ QStringLiteral(R"("([^"\\]|\\.)*"(?=\s*:))") };
        static const QRegularExpression stringPattern{ QStringLiteral(R"("([^"\\]|\\.)*")") };
        static const QRegularExpression numberPattern{ QStringLiteral(R"(-?\b\d+(\.\d+)?([eE][+-]?\d+)?\b)") };
        static const QRegularExpression literalPattern{ QStringLiteral(R"(\b(true|false|null)\b)") };
        static const QRegularExpression punctuationPattern{ QStringLiteral(R"([{}\[\]:,])") };

        auto applyAll{ [&](const QRegularExpression& pattern, const QTextCharFormat& format) {
            auto it{ pattern.globalMatch(text) };
            while (it.hasNext())
            {
                const auto match{ it.next() };
                setFormat(match.capturedStart(), match.capturedLength(), format);
            }
        } };

        applyAll(punctuationPattern, m_punctuationFormat);
        applyAll(numberPattern, m_numberFormat);
        applyAll(literalPattern, m_literalFormat);
        applyAll(stringPattern, m_stringFormat);
        applyAll(keyPattern, m_keyFormat);
    }
} // namespace qvistools
