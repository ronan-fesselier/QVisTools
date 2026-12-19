#include "ExportFileNaming.h"

#include <QDateTime>
#include <QRegularExpression>

namespace qvistools::ExportFileNaming
{
    QString defaultExportFileName(const QString& prefix, const QString& shipId, const QString& extension)
    {
        static const QRegularExpression invalidFileNameChars{ QStringLiteral("[^A-Za-z0-9._-]") };

        auto sanitizedShipId{ shipId };
        sanitizedShipId.replace(invalidFileNameChars, QStringLiteral("_"));

        return prefix + QStringLiteral("_") + sanitizedShipId + QStringLiteral("_") +
               QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss")) + QStringLiteral(".") +
               extension;
    }

    QString ensureExtension(const QString& fileName, const QString& extension)
    {
        const auto suffix{ QStringLiteral(".") + extension };
        if (fileName.endsWith(suffix, Qt::CaseInsensitive))
        {
            return fileName;
        }
        return fileName + suffix;
    }
} // namespace qvistools::ExportFileNaming
