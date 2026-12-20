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
        [[nodiscard]] virtual QSize sizeHint(
            const QStyleOptionViewItem& option, const QModelIndex& index) const override;

    protected:
        [[nodiscard]] virtual QString rowName(const QModelIndex& index) const override;
        [[nodiscard]] virtual QString tooltipFor(
            const QModelIndex& index,
            const std::vector<ChipSegment>& segments,
            std::size_t segmentIndex) const override;
    };
} // namespace qvistools
