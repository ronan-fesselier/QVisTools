#pragma once

#include "app/SdkQtTypes.h"

#include <viscore/gmod/NodeCategory.h>
#include <viscore/gmod/Pmod.h>

#include <dnv/vista/sdk/core/MetadataTag.h>

#include <QAbstractItemModel>
#include <QString>

#include <cstddef>
#include <deque>
#include <optional>
#include <set>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace qvistools
{
    class PmodTreeModel final : public QAbstractItemModel
    {
        Q_OBJECT

    public:
        enum Role
        {
            PmodNodeRole = Qt::UserRole + 1,
            PmodTagRole,
            PmodSecondaryLabelRole
        };

        explicit PmodTreeModel(QObject* parent = nullptr);

        struct SecondaryGroupKey
        {
            const viscore::gmod::PmodNode* node;
            QString secondaryLabel;

            bool operator==(const SecondaryGroupKey& other) const noexcept
            {
                return node == other.node && secondaryLabel == other.secondaryLabel;
            }
        };

        struct SecondaryGroupKeyHash
        {
            std::size_t operator()(const SecondaryGroupKey& key) const noexcept
            {
                return std::hash<const void*>{}(key.node) ^ (qHash(key.secondaryLabel) * 31);
            }
        };

        void setPmod(
            std::optional<viscore::gmod::Pmod> pmod,
            std::unordered_map<const viscore::gmod::PmodNode*, std::vector<std::vector<dnv::vista::sdk::MetadataTag>>>
                tagGroupsByNode = {},
            std::unordered_set<const viscore::gmod::PmodNode*> secondaryNodes = {},
            std::unordered_map<
                SecondaryGroupKey,
                std::vector<std::vector<dnv::vista::sdk::MetadataTag>>,
                SecondaryGroupKeyHash> tagGroupsBySecondary = {});

        void setShipId(const QString& shipId);
        [[nodiscard]] const QString& shipId() const noexcept;

        virtual QModelIndex index(int row, int column, const QModelIndex& parent = QModelIndex()) const override;
        virtual QModelIndex parent(const QModelIndex& index) const override;
        virtual int rowCount(const QModelIndex& parent = QModelIndex()) const override;
        virtual int columnCount(const QModelIndex& parent = QModelIndex()) const override;
        virtual bool hasChildren(const QModelIndex& parent = QModelIndex()) const override;
        virtual QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;

        [[nodiscard]] std::vector<const viscore::gmod::PmodNode*> chainFor(const QModelIndex& index) const;
        [[nodiscard]] std::set<viscore::gmod::NodeCategory> visibleCategories() const;
        [[nodiscard]] std::set<dnv::vista::sdk::CodebookName> visibleTagCategories() const;
        [[nodiscard]] std::size_t visibleRowCount() const;
        [[nodiscard]] std::size_t localIdCountFor(const viscore::gmod::PmodNode& node) const;

    private:
        struct Item
        {
            enum class Kind
            {
                Node,
                Tag,
                SecondaryGroup
            };

            Kind kind;
            const viscore::gmod::PmodNode* node{ nullptr };
            std::size_t tagGroupIndex{ 0 };
            QString secondaryLabel;
            bool isUnderSecondaryGroup{ false };
        };

        [[nodiscard]] bool isHiddenNode(const viscore::gmod::PmodNode& node) const;
        [[nodiscard]] bool hasNoTaggedDescendant(const viscore::gmod::PmodNode& node) const;
        [[nodiscard]] bool hasAnyTagGroups(const viscore::gmod::PmodNode& node) const;

        const std::vector<viscore::gmod::PmodNode*>& cachedSortedChildren(const viscore::gmod::PmodNode& node) const;
        const std::vector<const viscore::gmod::PmodNode*>& fusedChain(const viscore::gmod::PmodNode& node) const;
        const viscore::gmod::PmodNode* findChainStart(const viscore::gmod::PmodNode& node) const;

        QModelIndex rowOfChainStart(
            const viscore::gmod::PmodNode& chainStart, const viscore::gmod::PmodNode& parentNode) const;
        QModelIndex rowOfSecondaryGroup(const viscore::gmod::PmodNode& node, const QString& secondaryLabel) const;

        void collectVisibleCategories(
            const viscore::gmod::PmodNode& node, std::set<viscore::gmod::NodeCategory>& out) const;
        std::size_t countVisibleRows(const viscore::gmod::PmodNode& node) const;

        const std::vector<std::vector<dnv::vista::sdk::MetadataTag>>* tagGroupsFor(
            const viscore::gmod::PmodNode& node) const;
        const std::vector<QString>* secondaryLabelsFor(const viscore::gmod::PmodNode& node) const;
        const std::vector<std::vector<dnv::vista::sdk::MetadataTag>>* tagGroupsForSecondary(
            const viscore::gmod::PmodNode& node, const QString& secondaryLabel) const;

        Item* itemForNode(const viscore::gmod::PmodNode& node) const;
        Item* itemForTagGroup(const viscore::gmod::PmodNode& node, std::size_t tagGroupIndex) const;
        Item* itemForSecondaryGroup(const viscore::gmod::PmodNode& node, const QString& secondaryLabel) const;
        Item* itemForSecondaryTagGroup(
            const viscore::gmod::PmodNode& node, const QString& secondaryLabel, std::size_t tagGroupIndex) const;

        std::optional<viscore::gmod::Pmod> m_pmod;
        QString m_shipId;
        std::unordered_map<const viscore::gmod::PmodNode*, std::vector<std::vector<dnv::vista::sdk::MetadataTag>>>
            m_tagGroupsByNode;
        std::unordered_set<const viscore::gmod::PmodNode*> m_secondaryNodes;
        std::unordered_map<
            SecondaryGroupKey,
            std::vector<std::vector<dnv::vista::sdk::MetadataTag>>,
            SecondaryGroupKeyHash>
            m_tagGroupsBySecondary;
        std::unordered_map<const viscore::gmod::PmodNode*, std::vector<QString>> m_secondaryLabelsByNode;
        mutable std::unordered_map<const viscore::gmod::PmodNode*, std::vector<viscore::gmod::PmodNode*>>
            m_sortedChildrenCache;
        mutable std::unordered_map<const viscore::gmod::PmodNode*, std::vector<const viscore::gmod::PmodNode*>>
            m_chainCache;
        mutable std::unordered_map<const viscore::gmod::PmodNode*, bool> m_noTaggedDescendantCache;
        mutable std::deque<Item> m_items;
        mutable std::unordered_map<const viscore::gmod::PmodNode*, Item*> m_nodeItemCache;
        mutable std::unordered_map<const viscore::gmod::PmodNode*, std::vector<Item*>> m_tagItemCache;
        mutable std::unordered_map<SecondaryGroupKey, Item*, SecondaryGroupKeyHash> m_secondaryGroupItemCache;
        mutable std::unordered_map<SecondaryGroupKey, std::vector<Item*>, SecondaryGroupKeyHash>
            m_secondaryTagItemCache;
    };
} // namespace qvistools
