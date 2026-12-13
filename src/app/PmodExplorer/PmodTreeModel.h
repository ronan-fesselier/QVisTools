#pragma once

#include "app/SdkQtTypes.h"

#include <viscore/gmod/NodeCategory.h>
#include <viscore/gmod/Pmod.h>

#include <QAbstractItemModel>

#include <optional>
#include <set>
#include <unordered_map>
#include <vector>

namespace qvistools
{
    class PmodTreeModel final : public QAbstractItemModel
    {
        Q_OBJECT

    public:
        enum Role
        {
            PmodNodeRole = Qt::UserRole + 1
        };

        explicit PmodTreeModel(QObject* parent = nullptr);

        void setPmod(std::optional<viscore::gmod::Pmod> pmod);

        virtual QModelIndex index(int row, int column, const QModelIndex& parent = QModelIndex()) const override;
        virtual QModelIndex parent(const QModelIndex& index) const override;
        virtual int rowCount(const QModelIndex& parent = QModelIndex()) const override;
        virtual int columnCount(const QModelIndex& parent = QModelIndex()) const override;
        virtual QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;

        [[nodiscard]] std::vector<const viscore::gmod::PmodNode*> chainFor(const QModelIndex& index) const;
        [[nodiscard]] std::set<viscore::gmod::NodeCategory> visibleCategories() const;
        [[nodiscard]] std::size_t visibleRowCount() const;

    private:
        [[nodiscard]] bool isHiddenNode(const viscore::gmod::PmodNode& node) const;

        const std::vector<viscore::gmod::PmodNode*>& cachedSortedChildren(const viscore::gmod::PmodNode& node) const;
        const std::vector<const viscore::gmod::PmodNode*>& fusedChain(const viscore::gmod::PmodNode& node) const;
        const viscore::gmod::PmodNode* findChainStart(const viscore::gmod::PmodNode& node) const;

        void collectVisibleCategories(
            const viscore::gmod::PmodNode& node, std::set<viscore::gmod::NodeCategory>& out) const;
        std::size_t countVisibleRows(const viscore::gmod::PmodNode& node) const;

        std::optional<viscore::gmod::Pmod> m_pmod;
        mutable std::unordered_map<const viscore::gmod::PmodNode*, std::vector<viscore::gmod::PmodNode*>>
            m_sortedChildrenCache;
        mutable std::unordered_map<const viscore::gmod::PmodNode*, std::vector<const viscore::gmod::PmodNode*>>
            m_chainCache;
    };
} // namespace qvistools
