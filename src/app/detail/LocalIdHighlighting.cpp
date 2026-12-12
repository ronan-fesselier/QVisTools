#include "LocalIdHighlighting.h"

#include <QRegularExpression>

namespace qvistools::detail
{
    namespace
    {
        const QRegularExpression& customMetadataTagPattern()
        {
            static const QRegularExpression PATTERN{ QStringLiteral(
                R"((funct\.svc|maint\.cat|act\.type|qty|cnt|calc|state|cmd|type|pos)~([^/]+))") };
            return PATTERN;
        }
    } // namespace

    QString highlightCustomMetadataTags(const QString& idText)
    {
        QString html{ idText.toHtmlEscaped() };
        QString result;
        qsizetype lastEnd{ 0 };
        auto it{ customMetadataTagPattern().globalMatch(html) };
        while (it.hasNext())
        {
            const auto match{ it.next() };
            result += html.sliced(lastEnd, match.capturedStart() - lastEnd);
            result += QStringLiteral("<span style=\"color: #b57edc; font-style: italic;\">%1~%2</span>")
                          .arg(match.captured(1), match.captured(2));
            lastEnd = match.capturedEnd();
        }
        result += html.sliced(lastEnd);

        return result;
    }

    bool containsCustomMetadataTags(const QString& idText)
    {
        return customMetadataTagPattern().match(idText).hasMatch();
    }
} // namespace qvistools::detail
