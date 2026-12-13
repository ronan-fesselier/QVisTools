#include "GmodSearchResultDelegate.h"

#include "app/detail/QStringUtils.h"
#include "app/SdkQtTypes.h"

#include <viscore/gmod/AncestorPath.h>
#include <viscore/gmod/NodeCategory.h>

#include <dnv/vista/sdk/core/GmodNode.h>

#include <string_view>

namespace qvistools
{
    GmodSearchResultDelegate::GmodSearchResultDelegate(QObject* parent)
        : ChipTreeItemDelegate{ parent }
    {}

    QString GmodSearchResultDelegate::rowName(const QModelIndex& index) const
    {
        const auto* node{ index.data(NodeRole).value<const dnv::vista::sdk::GmodNode*>() };
        if (node == nullptr)
        {
            return {};
        }

        const auto& metadata{ node->metadata() };
        const auto name{ metadata.commonName().has_value() ? std::string_view(*metadata.commonName())
                                                           : metadata.name() };
        return detail::toQString(name);
    }

    std::vector<ChipSegment> GmodSearchResultDelegate::buildSegments(const QModelIndex& index) const
    {
        const auto* node{ index.data(NodeRole).value<const dnv::vista::sdk::GmodNode*>() };
        if (node == nullptr)
        {
            return {};
        }

        const auto* parent{ index.data(ParentRole).value<const dnv::vista::sdk::GmodNode*>() };

        std::vector<ChipSegment> segments;
        if (parent != nullptr)
        {
            for (const auto* ancestor : viscore::gmod::shortAncestorPath(*parent))
            {
                const auto category{ viscore::gmod::categoryOf(*ancestor) };
                segments.push_back({ detail::toQString(ancestor->code()), categoryColor(category), category });
            }
        }
        {
            const auto category{ viscore::gmod::categoryOf(*node) };
            segments.push_back({ detail::toQString(node->code()), categoryColor(category), category });
        }

        return segments;
    }
} // namespace qvistools
