#include "GmodTreeItemDelegate.h"

#include "app/detail/QStringUtils.h"
#include "app/SdkQtTypes.h"
#include "GmodTreeModel.h"

#include <viscore/gmod/NodeCategory.h>

#include <dnv/vista/sdk/core/GmodNode.h>

#include <string_view>

namespace qvistools
{
    GmodTreeItemDelegate::GmodTreeItemDelegate(QObject* parent)
        : ChipTreeItemDelegate{ parent }
    {}

    QString GmodTreeItemDelegate::rowName(const QModelIndex& index) const
    {
        const auto* node{ index.data(GmodTreeModel::NodeRole).value<const dnv::vista::sdk::GmodNode*>() };
        if (node == nullptr)
        {
            return {};
        }

        const auto& metadata{ node->metadata() };
        const auto name{ metadata.commonName().has_value() ? std::string_view(*metadata.commonName())
                                                           : metadata.name() };
        return detail::toQString(name);
    }

    std::vector<ChipSegment> GmodTreeItemDelegate::buildSegments(const QModelIndex& index) const
    {
        const auto* node{ index.data(GmodTreeModel::NodeRole).value<const dnv::vista::sdk::GmodNode*>() };
        if (node == nullptr)
        {
            return {};
        }

        const auto* productNode{ index.data(GmodTreeModel::ProductNodeRole).value<const dnv::vista::sdk::GmodNode*>() };
        const auto* skippedParentNode{
            index.data(GmodTreeModel::SkippedParentNodeRole).value<const dnv::vista::sdk::GmodNode*>()
        };

        const auto linkIcon{ [](bool mappable) { return mappable ? ChipIcon::Link : ChipIcon::None; } };

        std::vector<ChipSegment> segments;
        if (skippedParentNode != nullptr)
        {
            const auto category{ viscore::gmod::categoryOf(*skippedParentNode) };
            segments.push_back({ detail::toQString(skippedParentNode->code()),
                                 categoryColor(category),
                                 category,
                                 linkIcon(skippedParentNode->isMappable()) });
        }
        {
            const auto category{ viscore::gmod::categoryOf(*node) };
            segments.push_back(
                { detail::toQString(node->code()), categoryColor(category), category, linkIcon(node->isMappable()) });
        }
        if (productNode != nullptr)
        {
            const auto category{ viscore::gmod::categoryOf(*productNode) };
            segments.push_back({ detail::toQString(productNode->code()),
                                 categoryColor(category),
                                 category,
                                 linkIcon(productNode->isMappable()) });
        }

        return segments;
    }
} // namespace qvistools
