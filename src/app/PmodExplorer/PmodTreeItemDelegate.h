#pragma once

#include "app/shared/ChipTreeItemDelegate.h"

#include <dnv/vista/sdk/core/CodebookName.h>

namespace qvistools
{
    [[nodiscard]] QColor tagChipColor(dnv::vista::sdk::CodebookName name);

    class PmodTreeItemDelegate final : public ChipTreeItemDelegate
    {
        Q_OBJECT

    public:
        explicit PmodTreeItemDelegate(QObject* parent = nullptr);

        [[nodiscard]] virtual std::vector<ChipSegment> buildSegments(const QModelIndex& index) const override;
        [[nodiscard]] virtual QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override;

    protected:
        [[nodiscard]] virtual QString rowName(const QModelIndex& index) const override;
    };
} // namespace qvistools
