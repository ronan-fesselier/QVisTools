#pragma once

#include <QSyntaxHighlighter>
#include <QTextCharFormat>

class QTextDocument;

namespace qvistools
{
    class JsonSyntaxHighlighter final : public QSyntaxHighlighter
    {
        Q_OBJECT

    public:
        explicit JsonSyntaxHighlighter(QTextDocument* document);

    protected:
        void highlightBlock(const QString& text) override;

    private:
        QTextCharFormat m_keyFormat;
        QTextCharFormat m_stringFormat;
        QTextCharFormat m_numberFormat;
        QTextCharFormat m_literalFormat;
        QTextCharFormat m_punctuationFormat;
    };
} // namespace qvistools
