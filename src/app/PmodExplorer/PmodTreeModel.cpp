#include "PmodTreeModel.h"

#include "app/detail/QStringUtils.h"

#include <viscore/gmod/NodeCategory.h>
#include <viscore/utils/StringUtils.h>

#include <QStringList>

#include <algorithm>
#include <compare>

namespace qvistools
{
    PmodTreeModel::PmodTreeModel(QObject* parent)
        : QAbstractItemModel{ parent }
    {}

    void PmodTreeModel::setPmod(
        std::optional<viscore::gmod::Pmod> pmod,
        std::unordered_map<const viscore::gmod::PmodNode*, std::vector<std::vector<dnv::vista::sdk::MetadataTag>>>
            tagGroupsByNode,
        std::unordered_set<const viscore::gmod::PmodNode*> secondaryNodes,
        std::unordered_map<
            SecondaryGroupKey,
            std::vector<std::vector<dnv::vista::sdk::MetadataTag>>,
            SecondaryGroupKeyHash> tagGroupsBySecondary)
    {
        beginResetModel();
        m_pmod = std::move(pmod);
        m_tagGroupsByNode = std::move(tagGroupsByNode);
        m_secondaryNodes = std::move(secondaryNodes);
        m_tagGroupsBySecondary = std::move(tagGroupsBySecondary);

        m_secondaryLabelsByNode.clear();
        for (const auto& [key, groups] : m_tagGroupsBySecondary)
        {
            auto& labels{ m_secondaryLabelsByNode[key.node] };
            if (std::find(labels.begin(), labels.end(), key.secondaryLabel) == labels.end())
            {
                labels.push_back(key.secondaryLabel);
            }
        }
        for (auto& [node, labels] : m_secondaryLabelsByNode)
        {
            std::sort(labels.begin(), labels.end());
        }

        m_sortedChildrenCache.clear();
        m_chainCache.clear();
        m_noTaggedDescendantCache.clear();
        m_items.clear();
        m_nodeItemCache.clear();
        m_tagItemCache.clear();
        m_secondaryGroupItemCache.clear();
        m_secondaryTagItemCache.clear();
        endResetModel();
    }

    void PmodTreeModel::setShipId(const QString& shipId)
    {
        if (m_shipId == shipId)
        {
            return;
        }
        m_shipId = shipId;
        if (m_pmod.has_value())
        {
            emit dataChanged(index(0, 0), index(0, 0));
        }
    }

    const QString& PmodTreeModel::shipId() const noexcept
    {
        return m_shipId;
    }

    QModelIndex PmodTreeModel::index(int row, int column, const QModelIndex& parent) const
    {
        if (!hasIndex(row, column, parent) || !m_pmod.has_value())
        {
            return {};
        }

        if (!parent.isValid())
        {
            if (row != 0)
            {
                return {};
            }
            return createIndex(row, column, itemForNode(m_pmod->rootNode()));
        }

        const auto* parentItem{ static_cast<Item*>(parent.internalPointer()) };
        if (parentItem->kind == Item::Kind::Tag)
        {
            return {};
        }

        if (row < 0)
        {
            return {};
        }
        const auto uRow{ static_cast<std::size_t>(row) };

        if (parentItem->kind == Item::Kind::SecondaryGroup)
        {
            const auto* tagGroups{ tagGroupsForSecondary(*parentItem->node, parentItem->secondaryLabel) };
            if (tagGroups == nullptr || uRow >= tagGroups->size())
            {
                return {};
            }
            return createIndex(
                row, column, itemForSecondaryTagGroup(*parentItem->node, parentItem->secondaryLabel, uRow));
        }

        const auto* effective{ fusedChain(*parentItem->node).back() };
        const auto& children{ cachedSortedChildren(*effective) };

        const auto* tagGroups{ tagGroupsFor(*effective) };
        const auto nTagGroups{ tagGroups != nullptr ? tagGroups->size() : 0 };

        if (uRow < nTagGroups)
        {
            return createIndex(row, column, itemForTagGroup(*effective, uRow));
        }

        const auto* secondaryLabels{ secondaryLabelsFor(*effective) };
        const auto nSecondaryGroups{ secondaryLabels != nullptr ? secondaryLabels->size() : 0 };
        const auto secondaryRow{ uRow - nTagGroups };

        if (secondaryRow < nSecondaryGroups)
        {
            return createIndex(row, column, itemForSecondaryGroup(*effective, (*secondaryLabels)[secondaryRow]));
        }

        const auto childRow{ secondaryRow - nSecondaryGroups };
        if (childRow >= children.size())
        {
            return {};
        }

        return createIndex(row, column, itemForNode(*children[childRow]));
    }

    QModelIndex PmodTreeModel::parent(const QModelIndex& index) const
    {
        if (!index.isValid())
        {
            return {};
        }

        const auto* item{ static_cast<Item*>(index.internalPointer()) };

        if (item->kind == Item::Kind::Tag && item->isUnderSecondaryGroup)
        {
            return rowOfSecondaryGroup(*item->node, item->secondaryLabel);
        }

        if (item->kind == Item::Kind::Tag || item->kind == Item::Kind::SecondaryGroup)
        {
            const auto* chainStart{ findChainStart(*item->node) };
            auto* parentNode{ chainStart->parent() };
            while (parentNode != nullptr && isHiddenNode(*parentNode))
            {
                parentNode = parentNode->parent();
            }

            if (parentNode == nullptr)
            {
                return createIndex(0, 0, itemForNode(*chainStart));
            }

            return rowOfChainStart(*chainStart, *parentNode);
        }

        auto* parentNode{ item->node->parent() };
        while (parentNode != nullptr && isHiddenNode(*parentNode))
        {
            parentNode = parentNode->parent();
        }
        if (parentNode == nullptr)
        {
            return {};
        }

        const auto* chainStart{ findChainStart(*parentNode) };
        auto* grandParentNode{ chainStart->parent() };
        while (grandParentNode != nullptr && isHiddenNode(*grandParentNode))
        {
            grandParentNode = grandParentNode->parent();
        }

        if (grandParentNode == nullptr)
        {
            return createIndex(0, 0, itemForNode(*chainStart));
        }

        return rowOfChainStart(*chainStart, *grandParentNode);
    }

    int PmodTreeModel::rowCount(const QModelIndex& parent) const
    {
        if (parent.column() > 0 || !m_pmod.has_value())
        {
            return 0;
        }

        if (!parent.isValid())
        {
            return 1;
        }

        const auto* parentItem{ static_cast<Item*>(parent.internalPointer()) };
        if (parentItem->kind == Item::Kind::Tag)
        {
            return 0;
        }

        if (parentItem->kind == Item::Kind::SecondaryGroup)
        {
            const auto* tagGroups{ tagGroupsForSecondary(*parentItem->node, parentItem->secondaryLabel) };
            return tagGroups != nullptr ? static_cast<int>(tagGroups->size()) : 0;
        }

        const auto* effective{ fusedChain(*parentItem->node).back() };
        const auto nNodes{ cachedSortedChildren(*effective).size() };
        const auto* tagGroups{ tagGroupsFor(*effective) };
        const auto nTagGroups{ tagGroups != nullptr ? tagGroups->size() : 0 };
        const auto* secondaryLabels{ secondaryLabelsFor(*effective) };
        const auto nSecondaryGroups{ secondaryLabels != nullptr ? secondaryLabels->size() : 0 };
        return static_cast<int>(nNodes + nTagGroups + nSecondaryGroups);
    }

    int PmodTreeModel::columnCount(const QModelIndex& /*parent*/) const
    {
        return 1;
    }

    bool PmodTreeModel::hasChildren(const QModelIndex& parent) const
    {
        return rowCount(parent) > 0;
    }

    QVariant PmodTreeModel::data(const QModelIndex& index, int role) const
    {
        if (!index.isValid())
        {
            return {};
        }

        const auto* item{ static_cast<Item*>(index.internalPointer()) };

        if (item->kind == Item::Kind::Tag)
        {
            const auto* tagGroups{ item->isUnderSecondaryGroup
                                       ? tagGroupsForSecondary(*item->node, item->secondaryLabel)
                                       : tagGroupsFor(*item->node) };
            Q_ASSERT(tagGroups != nullptr && item->tagGroupIndex < tagGroups->size());
            const auto& tags{ (*tagGroups)[item->tagGroupIndex] };

            switch (role)
            {
                case Qt::DisplayRole:
                {
                    QStringList parts;
                    parts.reserve(static_cast<int>(tags.size()));
                    for (const auto& tag : tags)
                    {
                        parts << detail::toQString(tag.toString());
                    }
                    return parts.join(QStringLiteral(" "));
                }
                case PmodTagRole:
                    return QVariant::fromValue(static_cast<const std::vector<dnv::vista::sdk::MetadataTag>*>(&tags));
                default:
                    return {};
            }
        }

        if (item->kind == Item::Kind::SecondaryGroup)
        {
            switch (role)
            {
                case Qt::DisplayRole:
                case PmodSecondaryLabelRole:
                    return item->secondaryLabel;
                default:
                    return {};
            }
        }

        switch (role)
        {
            case Qt::DisplayRole:
                return detail::toQString(item->node->node().toString());
            case PmodNodeRole:
                return QVariant::fromValue(item->node);
            default:
                return {};
        }
    }

    std::vector<const viscore::gmod::PmodNode*> PmodTreeModel::chainFor(const QModelIndex& index) const
    {
        if (!index.isValid())
        {
            return {};
        }
        const auto* item{ static_cast<Item*>(index.internalPointer()) };
        if (item->kind != Item::Kind::Node)
        {
            return {};
        }
        return fusedChain(*item->node);
    }

    std::set<viscore::gmod::NodeCategory> PmodTreeModel::visibleCategories() const
    {
        std::set<viscore::gmod::NodeCategory> categories;
        if (m_pmod.has_value())
        {
            collectVisibleCategories(m_pmod->rootNode(), categories);
        }
        return categories;
    }

    std::set<dnv::vista::sdk::CodebookName> PmodTreeModel::visibleTagCategories() const
    {
        std::set<dnv::vista::sdk::CodebookName> categories;
        for (const auto& [unusedNode, tagGroups] : m_tagGroupsByNode)
        {
            for (const auto& tags : tagGroups)
            {
                for (const auto& tag : tags)
                {
                    categories.insert(tag.name());
                }
            }
        }
        for (const auto& [unusedKey, tagGroups] : m_tagGroupsBySecondary)
        {
            for (const auto& tags : tagGroups)
            {
                for (const auto& tag : tags)
                {
                    categories.insert(tag.name());
                }
            }
        }
        return categories;
    }

    std::size_t PmodTreeModel::visibleRowCount() const
    {
        if (!m_pmod.has_value())
        {
            return 0;
        }
        return countVisibleRows(m_pmod->rootNode());
    }

    std::size_t PmodTreeModel::localIdCountFor(const viscore::gmod::PmodNode& node) const
    {
        std::size_t count{ 0 };

        if (const auto* tagGroups{ tagGroupsFor(node) })
        {
            count += tagGroups->size();
        }

        if (const auto* labels{ secondaryLabelsFor(node) })
        {
            for (const auto& label : *labels)
            {
                if (const auto* tagGroups{ tagGroupsForSecondary(node, label) })
                {
                    count += tagGroups->size();
                }
            }
        }

        return count;
    }

    bool PmodTreeModel::isHiddenNode(const viscore::gmod::PmodNode& node) const
    {
        if (hasAnyTagGroups(node))
        {
            return false;
        }

        if (m_secondaryNodes.contains(&node) && hasNoTaggedDescendant(node))
        {
            return true;
        }

        const auto category{ viscore::gmod::categoryOf(node.node()) };

        if (category == viscore::gmod::NodeCategory::FunctionSelection ||
            category == viscore::gmod::NodeCategory::ProductSelection)
        {
            return true;
        }

        if (category == viscore::gmod::NodeCategory::FunctionComposition && node.children().size() == 1)
        {
            return true;
        }

        if (category == viscore::gmod::NodeCategory::ProductType && !node.children().empty())
        {
            return true;
        }

        if (category == viscore::gmod::NodeCategory::ProductFunctionGroup && node.children().size() == 1)
        {
            return true;
        }

        return false;
    }

    bool PmodTreeModel::hasNoTaggedDescendant(const viscore::gmod::PmodNode& node) const
    {
        auto it{ m_noTaggedDescendantCache.find(&node) };
        if (it != m_noTaggedDescendantCache.end())
        {
            return it->second;
        }

        m_noTaggedDescendantCache.emplace(&node, true);

        bool result{ !hasAnyTagGroups(node) };
        if (result)
        {
            for (const auto* child : node.children())
            {
                if (!hasNoTaggedDescendant(*child))
                {
                    result = false;
                    break;
                }
            }
        }

        m_noTaggedDescendantCache[&node] = result;
        return result;
    }

    const std::vector<viscore::gmod::PmodNode*>& PmodTreeModel::cachedSortedChildren(
        const viscore::gmod::PmodNode& node) const
    {
        auto it{ m_sortedChildrenCache.find(&node) };
        if (it != m_sortedChildrenCache.end())
        {
            return it->second;
        }

        std::vector<viscore::gmod::PmodNode*> children;
        for (auto* child : node.children())
        {
            if (isHiddenNode(*child))
            {
                const auto& grandChildren{ cachedSortedChildren(*child) };
                children.insert(children.end(), grandChildren.begin(), grandChildren.end());
            }
            else
            {
                children.push_back(child);
            }
        }

        std::stable_sort(
            children.begin(), children.end(), [](const viscore::gmod::PmodNode* a, const viscore::gmod::PmodNode* b) {
                return viscore::utils::naturalCompare(a->node().toString(), b->node().toString()) ==
                       std::strong_ordering::less;
            });

        return m_sortedChildrenCache.emplace(&node, std::move(children)).first->second;
    }

    const std::vector<const viscore::gmod::PmodNode*>& PmodTreeModel::fusedChain(
        const viscore::gmod::PmodNode& node) const
    {
        auto it{ m_chainCache.find(&node) };
        if (it != m_chainCache.end())
        {
            return it->second;
        }

        std::vector<const viscore::gmod::PmodNode*> chain;
        const auto& children{ cachedSortedChildren(node) };

        if (children.size() == 1 && !hasAnyTagGroups(node))
        {
            const auto* child{ children.front() };
            const bool isGroup{
                viscore::gmod::categoryOf(node.node()) == viscore::gmod::NodeCategory::AssetFunctionGroup ||
                viscore::gmod::categoryOf(child->node()) == viscore::gmod::NodeCategory::AssetFunctionGroup
            };

            if (!isGroup)
            {
                const auto& childChain{ fusedChain(*child) };
                chain.push_back(&node);
                chain.insert(chain.end(), childChain.begin(), childChain.end());
            }
            else
            {
                chain.push_back(&node);
            }
        }
        else
        {
            chain.push_back(&node);
        }

        return m_chainCache.emplace(&node, std::move(chain)).first->second;
    }

    const viscore::gmod::PmodNode* PmodTreeModel::findChainStart(const viscore::gmod::PmodNode& node) const
    {
        const viscore::gmod::PmodNode* current{ &node };
        while (true)
        {
            auto* p{ current->parent() };
            while (p != nullptr && isHiddenNode(*p))
            {
                p = p->parent();
            }
            if (p == nullptr)
            {
                break;
            }
            const auto& siblings{ cachedSortedChildren(*p) };
            if (siblings.size() == 1 && siblings.front() == current && !hasAnyTagGroups(*p))
            {
                const bool isGroup{
                    viscore::gmod::categoryOf(p->node()) == viscore::gmod::NodeCategory::AssetFunctionGroup ||
                    viscore::gmod::categoryOf(current->node()) == viscore::gmod::NodeCategory::AssetFunctionGroup
                };
                if (!isGroup)
                {
                    current = p;
                }
                else
                {
                    break;
                }
            }
            else
            {
                break;
            }
        }
        return current;
    }

    QModelIndex PmodTreeModel::rowOfChainStart(
        const viscore::gmod::PmodNode& chainStart, const viscore::gmod::PmodNode& parentNode) const
    {
        const auto* parentChainStart{ findChainStart(parentNode) };
        const auto* parentEffective{ fusedChain(*parentChainStart).back() };

        const auto& siblings{ cachedSortedChildren(*parentEffective) };
        const auto it{ std::find(siblings.begin(), siblings.end(), &chainStart) };
        Q_ASSERT(it != siblings.end());

        const auto* parentTagGroups{ tagGroupsFor(*parentEffective) };
        const auto parentNTagGroups{ parentTagGroups != nullptr ? parentTagGroups->size() : 0 };

        const auto* parentSecondaryLabels{ secondaryLabelsFor(*parentEffective) };
        const auto parentNSecondaryGroups{ parentSecondaryLabels != nullptr ? parentSecondaryLabels->size() : 0 };

        return createIndex(
            static_cast<int>(
                parentNTagGroups + parentNSecondaryGroups + static_cast<std::size_t>(it - siblings.begin())),
            0,
            itemForNode(chainStart));
    }

    QModelIndex PmodTreeModel::rowOfSecondaryGroup(
        const viscore::gmod::PmodNode& node, const QString& secondaryLabel) const
    {
        const auto* tagGroups{ tagGroupsFor(node) };
        const auto nTagGroups{ tagGroups != nullptr ? tagGroups->size() : 0 };
        const auto* secondaryLabels{ secondaryLabelsFor(node) };
        Q_ASSERT(secondaryLabels != nullptr);
        const auto it{ std::find(secondaryLabels->begin(), secondaryLabels->end(), secondaryLabel) };
        Q_ASSERT(it != secondaryLabels->end());
        return createIndex(
            static_cast<int>(nTagGroups + static_cast<std::size_t>(it - secondaryLabels->begin())),
            0,
            itemForSecondaryGroup(node, secondaryLabel));
    }

    void PmodTreeModel::collectVisibleCategories(
        const viscore::gmod::PmodNode& node, std::set<viscore::gmod::NodeCategory>& out) const
    {
        for (const auto* chainNode : fusedChain(node))
        {
            out.insert(viscore::gmod::categoryOf(chainNode->node()));
        }

        const auto* effective{ fusedChain(node).back() };
        for (const auto* child : cachedSortedChildren(*effective))
        {
            collectVisibleCategories(*child, out);
        }
    }

    std::size_t PmodTreeModel::countVisibleRows(const viscore::gmod::PmodNode& node) const
    {
        std::size_t count{ 1 };
        const auto* effective{ fusedChain(node).back() };
        for (const auto* child : cachedSortedChildren(*effective))
        {
            count += countVisibleRows(*child);
        }
        return count;
    }

    const std::vector<std::vector<dnv::vista::sdk::MetadataTag>>* PmodTreeModel::tagGroupsFor(
        const viscore::gmod::PmodNode& node) const
    {
        const auto it{ m_tagGroupsByNode.find(&node) };
        return it != m_tagGroupsByNode.end() ? &it->second : nullptr;
    }

    bool PmodTreeModel::hasAnyTagGroups(const viscore::gmod::PmodNode& node) const
    {
        return m_tagGroupsByNode.contains(&node) || m_secondaryLabelsByNode.contains(&node);
    }

    const std::vector<QString>* PmodTreeModel::secondaryLabelsFor(const viscore::gmod::PmodNode& node) const
    {
        const auto it{ m_secondaryLabelsByNode.find(&node) };
        return it != m_secondaryLabelsByNode.end() ? &it->second : nullptr;
    }

    const std::vector<std::vector<dnv::vista::sdk::MetadataTag>>* PmodTreeModel::tagGroupsForSecondary(
        const viscore::gmod::PmodNode& node, const QString& secondaryLabel) const
    {
        const auto it{ m_tagGroupsBySecondary.find(SecondaryGroupKey{ &node, secondaryLabel }) };
        return it != m_tagGroupsBySecondary.end() ? &it->second : nullptr;
    }

    PmodTreeModel::Item* PmodTreeModel::itemForNode(const viscore::gmod::PmodNode& node) const
    {
        auto it{ m_nodeItemCache.find(&node) };
        if (it != m_nodeItemCache.end())
        {
            return it->second;
        }

        m_items.push_back(Item{ Item::Kind::Node, &node, 0, {} });
        auto* item{ &m_items.back() };
        m_nodeItemCache.emplace(&node, item);
        return item;
    }

    PmodTreeModel::Item* PmodTreeModel::itemForTagGroup(
        const viscore::gmod::PmodNode& node, std::size_t tagGroupIndex) const
    {
        auto& items{ m_tagItemCache[&node] };
        if (tagGroupIndex < items.size() && items[tagGroupIndex] != nullptr)
        {
            return items[tagGroupIndex];
        }

        if (items.size() <= tagGroupIndex)
        {
            items.resize(tagGroupIndex + 1, nullptr);
        }

        m_items.push_back(Item{ Item::Kind::Tag, &node, tagGroupIndex, {}, /*isUnderSecondaryGroup=*/false });
        auto* item{ &m_items.back() };
        items[tagGroupIndex] = item;
        return item;
    }

    PmodTreeModel::Item* PmodTreeModel::itemForSecondaryGroup(
        const viscore::gmod::PmodNode& node, const QString& secondaryLabel) const
    {
        const SecondaryGroupKey key{ &node, secondaryLabel };
        auto it{ m_secondaryGroupItemCache.find(key) };
        if (it != m_secondaryGroupItemCache.end())
        {
            return it->second;
        }

        m_items.push_back(Item{ Item::Kind::SecondaryGroup, &node, 0, secondaryLabel });
        auto* item{ &m_items.back() };
        m_secondaryGroupItemCache.emplace(key, item);
        return item;
    }

    PmodTreeModel::Item* PmodTreeModel::itemForSecondaryTagGroup(
        const viscore::gmod::PmodNode& node, const QString& secondaryLabel, std::size_t tagGroupIndex) const
    {
        const SecondaryGroupKey key{ &node, secondaryLabel };
        auto& items{ m_secondaryTagItemCache[key] };
        if (tagGroupIndex < items.size() && items[tagGroupIndex] != nullptr)
        {
            return items[tagGroupIndex];
        }

        if (items.size() <= tagGroupIndex)
        {
            items.resize(tagGroupIndex + 1, nullptr);
        }

        m_items.push_back(
            Item{ Item::Kind::Tag, &node, tagGroupIndex, secondaryLabel, /*isUnderSecondaryGroup=*/true });
        auto* item{ &m_items.back() };
        items[tagGroupIndex] = item;
        return item;
    }
} // namespace qvistools
