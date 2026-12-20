#pragma once

#include "GmodChipRenderer.h"

#include <QModelIndex>
#include <QPoint>
#include <QSize>
#include <QStyledItemDelegate>

#include <vector>

class QAbstractItemView;
class QHelpEvent;
class QPainter;
class QRect;
class QStyleOptionViewItem;

namespace qvistools
{
    class ChipTreeItemDelegate : public QStyledItemDelegate
    {
        Q_OBJECT

    public:
        explicit ChipTreeItemDelegate(QObject* parent = nullptr);

        virtual void paint(
            QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override;
        virtual QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override;
        virtual bool helpEvent(
            QHelpEvent* event,
            QAbstractItemView* view,
            const QStyleOptionViewItem& option,
            const QModelIndex& index) override;

        [[nodiscard]] virtual std::vector<ChipSegment> buildSegments(const QModelIndex& index) const = 0;

        static QPoint chipTopLeft(const QRect& rect);

    protected:
        [[nodiscard]] virtual QString rowName(const QModelIndex& index) const = 0;
        [[nodiscard]] virtual QString tooltipFor(
            const QModelIndex& index, const std::vector<ChipSegment>& segments, std::size_t segmentIndex) const;
    };
} // namespace qvistools
