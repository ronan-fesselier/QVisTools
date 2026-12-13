#include "PmodTreeItemDelegate.h"

#include "app/detail/QStringUtils.h"
#include "app/SdkQtTypes.h"
#include "PmodTreeModel.h"

#include <viscore/gmod/NodeCategory.h>
#include <viscore/gmod/PmodNode.h>

#include <dnv/vista/sdk/core/GmodNode.h>

#include <string_view>

namespace qvistools
{
    PmodTreeItemDelegate::PmodTreeItemDelegate(QObject* parent)
        : ChipTreeItemDelegate{ parent }
    {}

    QString PmodTreeItemDelegate::rowName(const QModelIndex& index) const
    {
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
        return detail::toQString(name);
    }

    std::vector<ChipSegment> PmodTreeItemDelegate::buildSegments(const QModelIndex& index) const
    {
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
} // namespace qvistools
