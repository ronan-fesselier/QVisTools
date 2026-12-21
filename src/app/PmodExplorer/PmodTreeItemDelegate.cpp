#include "PmodTreeItemDelegate.h"

#include "app/detail/QStringUtils.h"
#include "app/SdkQtTypes.h"
#include "PmodTreeModel.h"

#include <viscore/gmod/NodeCategory.h>
#include <viscore/gmod/PmodNode.h>

#include <dnv/vista/sdk/core/CodebookName.h>
#include <dnv/vista/sdk/core/GmodNode.h>
#include <dnv/vista/sdk/core/MetadataTag.h>

#include <QFontMetrics>
#include <QStyleOptionViewItem>

#include <algorithm>
#include <string_view>

namespace qvistools
{
    namespace
    {
        constexpr auto TAG_CHIP_CATEGORY{ viscore::gmod::NodeCategory::Other };
    } // namespace

    QColor tagChipColor(dnv::vista::sdk::CodebookName name)
    {
        switch (name)
        {
            case dnv::vista::sdk::CodebookName::Quantity:
                return QColor{ "#3987e5" };
            case dnv::vista::sdk::CodebookName::Content:
                return QColor{ "#199e70" };
            case dnv::vista::sdk::CodebookName::Calculation:
                return QColor{ "#d95926" };
            case dnv::vista::sdk::CodebookName::State:
                return QColor{ "#830078" };
            case dnv::vista::sdk::CodebookName::Command:
                return QColor{ "#9085e9" };
            case dnv::vista::sdk::CodebookName::Type:
                return QColor{ "#df9308" };
            case dnv::vista::sdk::CodebookName::Position:
                return QColor{ "#d55181" };
            case dnv::vista::sdk::CodebookName::Detail:
                return QColor{ "#e66767" };
            default:
                return QColor{ "#5a5a5a" };
        }
    }

    PmodTreeItemDelegate::PmodTreeItemDelegate(QObject* parent)
        : ChipTreeItemDelegate{ parent }
    {}

    std::vector<ChipSegment> PmodTreeItemDelegate::buildSegments(const QModelIndex& index) const
    {
        const auto tagGroupVariant{ index.data(PmodTreeModel::PmodTagRole) };
        if (tagGroupVariant.isValid())
        {
            const auto* tags{ tagGroupVariant.value<const std::vector<dnv::vista::sdk::MetadataTag>*>() };
            std::vector<ChipSegment> segments;
            segments.reserve(tags->size());
            for (const auto& tag : *tags)
            {
                const auto prefix{ dnv::vista::sdk::CodebookNames::toPrefix(tag.name()) };
                const auto text{ detail::toQString(prefix) + QStringLiteral("-") + detail::toQString(tag.value()) };
                segments.push_back({ text, tagChipColor(tag.name()), TAG_CHIP_CATEGORY });
            }
            return segments;
        }

        const auto* model{ qobject_cast<const PmodTreeModel*>(index.model()) };
        if (model == nullptr)
        {
            return {};
        }

        const auto chain{ model->chainFor(index) };

        std::vector<ChipSegment> segments;
        segments.reserve(chain.size());
        for (const auto* node : chain)
        {
            const auto category{ viscore::gmod::categoryOf(node->node()) };
            segments.push_back({ detail::toQString(node->node().toString()), categoryColor(category), category });
        }
        return segments;
    }

    QSize PmodTreeItemDelegate::sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const
    {
        auto size{ ChipTreeItemDelegate::sizeHint(option, index) };

        int width{ 0 };
        for (const auto& segment : buildSegments(index))
        {
            width += segmentWidth(option.fontMetrics, segment);
        }

        const auto name{ rowName(index) };
        if (!name.isEmpty())
        {
            width += CHIP_GROUP_SPACING + option.fontMetrics.horizontalAdvance(name);
        }

        size.setWidth(std::max(size.width(), width));
        return size;
    }

    QString PmodTreeItemDelegate::rowName(const QModelIndex& index) const
    {
        const auto secondaryLabel{ index.data(PmodTreeModel::PmodSecondaryLabelRole) };
        if (secondaryLabel.isValid())
        {
            return secondaryLabel.toString();
        }

        const auto* model{ qobject_cast<const PmodTreeModel*>(index.model()) };
        if (model == nullptr)
        {
            return {};
        }

        const auto chain{ model->chainFor(index) };
        if (chain.empty())
        {
            return {};
        }

        const auto& metadata{ chain.back()->node().metadata() };
        const auto name{ metadata.commonName().has_value() ? std::string_view(*metadata.commonName())
                                                           : metadata.name() };
        auto result{ detail::toQString(name) };

        if (!index.parent().isValid() && !model->shipId().isEmpty())
        {
            result += QStringLiteral(" (%1)").arg(model->shipId());
        }

        return result;
    }

    QString PmodTreeItemDelegate::tooltipFor(
        const QModelIndex& index, const std::vector<ChipSegment>& segments, std::size_t segmentIndex) const
    {
        const auto secondaryLabelVariant{ index.data(PmodTreeModel::PmodSecondaryLabelRole) };
        if (secondaryLabelVariant.isValid())
        {
            return secondaryLabelVariant.toString();
        }

        const auto tagGroupVariant{ index.data(PmodTreeModel::PmodTagRole) };
        if (tagGroupVariant.isValid())
        {
            const auto* tags{ tagGroupVariant.value<const std::vector<dnv::vista::sdk::MetadataTag>*>() };
            if (segmentIndex < tags->size())
            {
                const auto& tag{ (*tags)[segmentIndex] };
                const auto codebookName{ dnv::vista::sdk::CodebookNames::toString(tag.name()) };
                const auto label{ tr("%1: %2").arg(detail::toQString(codebookName), detail::toQString(tag.value())) };
                return tag.isCustom() ? tr("%1 (custom value)").arg(label) : label;
            }
            return ChipTreeItemDelegate::tooltipFor(index, segments, segmentIndex);
        }

        const auto* model{ qobject_cast<const PmodTreeModel*>(index.model()) };
        const auto chain{ model != nullptr ? model->chainFor(index) : std::vector<const viscore::gmod::PmodNode*>{} };

        if (model == nullptr || segmentIndex >= chain.size())
        {
            return ChipTreeItemDelegate::tooltipFor(index, segments, segmentIndex);
        }

        const auto& node{ *chain[segmentIndex] };
        const auto& metadata{ node.node().metadata() };
        const auto name{ metadata.commonName().has_value() ? std::string_view(*metadata.commonName())
                                                           : metadata.name() };

        const auto localIdCount{ model->localIdCountFor(node) };
        const auto localIdCountLine{
            localIdCount == 0
                ? QString{}
                : QStringLiteral("\n") + (localIdCount == 1 ? tr("1 LocalID") : tr("%1 LocalIDs").arg(localIdCount))
        };

        return tr("%1\n%2\n%3\nPath: %4%5")
            .arg(
                detail::toQString(node.node().code()),
                detail::toQString(name),
                detail::toQString(viscore::gmod::categoryName(segments[segmentIndex].category)),
                detail::toQString(node.pathString()),
                localIdCountLine);
    }
} // namespace qvistools
