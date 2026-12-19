#pragma once

#include <QString>

namespace qvistools::ExportFileNaming
{
    QString defaultExportFileName(const QString& prefix, const QString& shipId, const QString& extension);
    QString ensureExtension(const QString& fileName, const QString& extension);
} // namespace qvistools::ExportFileNaming
