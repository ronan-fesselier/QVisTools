#pragma once

#include "app/shared/ChipTreeItemDelegate.h"

namespace qvistools
{
    class GmodTreeItemDelegate final : public ChipTreeItemDelegate
    {
        Q_OBJECT

    public:
        explicit GmodTreeItemDelegate(QObject* parent = nullptr);

        [[nodiscard]] virtual std::vector<ChipSegment> buildSegments(const QModelIndex& index) const override;

    protected:
        [[nodiscard]] virtual QString rowName(const QModelIndex& index) const override;
    };
} // namespace qvistools
