#include "ChipTreeItemDelegate.h"

#include <viscore/gmod/NodeCategory.h>

#include "app/detail/QStringUtils.h"

#include <QAbstractItemView>
#include <QHelpEvent>
#include <QPainter>
#include <QToolTip>

#include <algorithm>

namespace qvistools
{
    ChipTreeItemDelegate::ChipTreeItemDelegate(QObject* parent)
        : QStyledItemDelegate{ parent }
    {}

    void ChipTreeItemDelegate::paint(
        QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const
    {
        const auto segments{ buildSegments(index) };
        if (segments.empty())
        {
            QStyledItemDelegate::paint(painter, option, index);
            return;
        }

        QStyleOptionViewItem opt{ option };
        initStyleOption(&opt, index);

        paintChipRow(painter, opt, rowName(index), segments);
    }

    QSize ChipTreeItemDelegate::sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const
    {
        auto size{ QStyledItemDelegate::sizeHint(option, index) };
        size.setHeight(std::max(size.height(), CHIP_HEIGHT + CHIP_VERTICAL_MARGIN));
        return size;
    }

    bool ChipTreeItemDelegate::helpEvent(
        QHelpEvent* event, QAbstractItemView* view, const QStyleOptionViewItem& option, const QModelIndex& index)
    {
        const auto segments{ buildSegments(index) };
        if (segments.empty())
        {
            return QStyledItemDelegate::helpEvent(event, view, option, index);
        }

        const QFontMetrics metrics{ option.font };
        const auto hit{ hitTest(metrics, chipTopLeft(option.rect), segments, event->pos()) };
        if (!hit.has_value())
        {
            return QStyledItemDelegate::helpEvent(event, view, option, index);
        }

        QToolTip::showText(event->globalPos(), tooltipFor(index, segments, *hit), view);
        return true;
    }

    QPoint ChipTreeItemDelegate::chipTopLeft(const QRect& rect)
    {
        return QPoint{ rect.left(), rect.top() + (rect.height() - CHIP_HEIGHT) / 2 };
    }

    QString ChipTreeItemDelegate::tooltipFor(
        const QModelIndex& /*index*/, const std::vector<ChipSegment>& segments, std::size_t segmentIndex) const
    {
        return detail::toQString(viscore::gmod::categoryName(segments[segmentIndex].category));
    }
} // namespace qvistools
