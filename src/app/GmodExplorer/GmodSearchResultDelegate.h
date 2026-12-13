#pragma once

#include "app/shared/ChipTreeItemDelegate.h"

namespace qvistools
{
    class GmodSearchResultDelegate final : public ChipTreeItemDelegate
    {
        Q_OBJECT

    public:
        enum Role
        {
            NodeRole = Qt::UserRole,
            ParentRole
        };

        explicit GmodSearchResultDelegate(QObject* parent = nullptr);

        [[nodiscard]] virtual std::vector<ChipSegment> buildSegments(const QModelIndex& index) const override;

    protected:
        [[nodiscard]] virtual QString rowName(const QModelIndex& index) const override;
    };
} // namespace qvistools
