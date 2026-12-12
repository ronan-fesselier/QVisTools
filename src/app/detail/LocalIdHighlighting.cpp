#include "LocalIdHighlighting.h"

#include <QRegularExpression>

namespace qvistools::detail
{
    QString highlightCustomMetadataTags(const QString& idText)
    {
        static const QRegularExpression PATTERN{ QStringLiteral(
            R"((funct\.svc|maint\.cat|act\.type|qty|cnt|calc|state|cmd|type|pos)~([^/]+))") };

        QString html{ idText.toHtmlEscaped() };
        QString result;
        qsizetype lastEnd{ 0 };
        auto it{ PATTERN.globalMatch(html) };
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
} // namespace qvistools::detail
