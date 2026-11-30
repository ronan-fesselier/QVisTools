#pragma once

#include <QLineEdit>
#include <QSizePolicy>
#include <QString>

namespace qvistools::detail
{
    inline constexpr int LINE_EDIT_CONTENT_PADDING{ 32 };

    inline void setFixedWidthToContent(QLineEdit* edit, const QString& referenceText)
    {
        edit->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        edit->setFixedWidth(edit->fontMetrics().horizontalAdvance(referenceText) + LINE_EDIT_CONTENT_PADDING);
    }
} // namespace qvistools::detail
