#pragma once

#include <QString>

namespace qvistools::detail
{
    [[nodiscard]] QString highlightCustomMetadataTags(const QString& idText);
    [[nodiscard]] bool containsCustomMetadataTags(const QString& idText);
} // namespace qvistools::detail
