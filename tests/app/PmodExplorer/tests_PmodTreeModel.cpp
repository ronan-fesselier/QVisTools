#include <app/PmodExplorer/PmodTreeModel.h>

#include <viscore/gmod/NodeCategory.h>
#include <viscore/gmod/Pmod.h>
#include <viscore/id/LocalId.h>

#include <dnv/vista/sdk/core/LocalId.h>
#include <dnv/vista/sdk/core/VIS.h>

#include <doctest/doctest.h>

#include <algorithm>
#include <functional>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace
{
    std::optional<viscore::gmod::Pmod> buildPmod(const std::string& shortPath)
    {
        const auto& vis{ dnv::vista::sdk::VIS::instance() };
        const auto& gmod{ vis.gmod(dnv::vista::sdk::VisVersion::v3_11a) };
        const auto& locations{ vis.locations(dnv::vista::sdk::VisVersion::v3_11a) };

        const auto path{ dnv::vista::sdk::GmodPath::fromShortPath(shortPath, gmod, locations) };
        REQUIRE(path.has_value());

        auto result{ viscore::gmod::Pmod::createFromPaths(dnv::vista::sdk::VisVersion::v3_11a, { *path }) };
        REQUIRE(result.pmod.has_value());
        return std::move(result.pmod);
    }

    dnv::vista::sdk::GmodPath pathFor(const std::string& shortPath)
    {
        const auto& vis{ dnv::vista::sdk::VIS::instance() };
        const auto& gmod{ vis.gmod(dnv::vista::sdk::VisVersion::v3_11a) };
        const auto& locations{ vis.locations(dnv::vista::sdk::VisVersion::v3_11a) };

        const auto path{ dnv::vista::sdk::GmodPath::fromShortPath(shortPath, gmod, locations) };
        REQUIRE(path.has_value());
        return *path;
    }

    dnv::vista::sdk::LocalId buildLocalId(
        const std::string& primaryShortPath,
        const std::optional<std::string>& secondaryShortPath,
        const std::string& quantityValue)
    {
        const auto primaryItem{ pathFor(primaryShortPath) };
        const std::optional<dnv::vista::sdk::GmodPath> secondaryItem{
            secondaryShortPath.has_value() ? std::optional{ pathFor(*secondaryShortPath) } : std::nullopt
        };

        const auto builderResult{ viscore::id::buildLocalIdBuilder(
            dnv::vista::sdk::VisVersion::v3_11a,
            primaryItem,
            secondaryItem,
            { { dnv::vista::sdk::CodebookName::Quantity, quantityValue } },
            false) };
        REQUIRE(builderResult.builder.has_value());
        return builderResult.builder->build();
    }

    void checkParentIndexRoundTrip(const qvistools::PmodTreeModel& model, const QModelIndex& parent)
    {
        for (int row{ 0 }; row < model.rowCount(parent); ++row)
        {
            const auto child{ model.index(row, 0, parent) };
            REQUIRE(child.isValid());
            CHECK(model.parent(child) == parent);
            checkParentIndexRoundTrip(model, child);
        }
    }

    void forEachIndex(
        const qvistools::PmodTreeModel& model,
        const QModelIndex& parent,
        const std::function<void(const QModelIndex&)>& visit)
    {
        for (int row{ 0 }; row < model.rowCount(parent); ++row)
        {
            const auto index{ model.index(row, 0, parent) };
            visit(index);
            forEachIndex(model, index, visit);
        }
    }
} // namespace

TEST_SUITE("PmodTreeModel")
{
    TEST_CASE("isHiddenNode hides a non-leaf ProductType node from the displayed chain")
    {
        auto pmod{ buildPmod("038.1/F101.1") };
        REQUIRE(pmod.has_value());

        const auto* productTypeNode{ pmod->nodeByPath(pathFor("038.1/F101")) };
        REQUIRE(productTypeNode != nullptr);
        REQUIRE(viscore::gmod::categoryOf(productTypeNode->node()) == viscore::gmod::NodeCategory::ProductType);
        REQUIRE_FALSE(productTypeNode->children().empty());

        qvistools::PmodTreeModel model;
        model.setPmod(std::move(pmod));

        bool productTypeNodeHasOwnRow{ false };
        forEachIndex(model, {}, [&model, productTypeNode, &productTypeNodeHasOwnRow](const QModelIndex& index) {
            for (const auto* node : model.chainFor(index))
            {
                if (node == productTypeNode)
                {
                    productTypeNodeHasOwnRow = true;
                }
            }
        });
        CHECK_FALSE(productTypeNodeHasOwnRow);

        checkParentIndexRoundTrip(model, {});
    }

    TEST_CASE("isHiddenNode hides a FunctionComposition node that has exactly one child")
    {
        auto pmod{ buildPmod("1254.2i") };
        REQUIRE(pmod.has_value());

        const auto* functionCompositionNode{ pmod->nodeByPath(pathFor("1254.2")) };
        REQUIRE(functionCompositionNode != nullptr);
        REQUIRE(
            viscore::gmod::categoryOf(functionCompositionNode->node()) ==
            viscore::gmod::NodeCategory::FunctionComposition);
        REQUIRE(functionCompositionNode->children().size() == 1);

        qvistools::PmodTreeModel model;
        model.setPmod(std::move(pmod));

        bool functionCompositionNodeHasOwnRow{ false };
        forEachIndex(
            model, {}, [&model, functionCompositionNode, &functionCompositionNodeHasOwnRow](const QModelIndex& index) {
                for (const auto* node : model.chainFor(index))
                {
                    if (node == functionCompositionNode)
                    {
                        functionCompositionNodeHasOwnRow = true;
                    }
                }
            });
        CHECK_FALSE(functionCompositionNodeHasOwnRow);

        checkParentIndexRoundTrip(model, {});
    }

    TEST_CASE("chainFor never contains a FunctionSelection or ProductSelection node")
    {
        auto pmod{ buildPmod("411.1/C101.31-2") };
        REQUIRE(pmod.has_value());

        qvistools::PmodTreeModel model;
        model.setPmod(std::move(pmod));

        forEachIndex(model, {}, [&model](const QModelIndex& index) {
            for (const auto* node : model.chainFor(index))
            {
                const auto category{ viscore::gmod::categoryOf(node->node()) };
                CHECK(category != viscore::gmod::NodeCategory::FunctionSelection);
                CHECK(category != viscore::gmod::NodeCategory::ProductSelection);
            }
        });
    }

    TEST_CASE("root row shows VE")
    {
        auto pmod{ buildPmod("411.1/C101.31-2") };
        REQUIRE(pmod.has_value());

        qvistools::PmodTreeModel model;
        model.setPmod(std::move(pmod));

        const auto root{ model.index(0, 0, {}) };
        REQUIRE(root.isValid());

        const auto chain{ model.chainFor(root) };
        REQUIRE_FALSE(chain.empty());
        CHECK(chain.front()->node().code() == "VE");
    }

    TEST_CASE("the leaf of the GmodPath is reachable and is the last row of the tree")
    {
        auto pmod{ buildPmod("411.1/C101.31-2") };
        REQUIRE(pmod.has_value());
        const auto* leafNode{ pmod->nodeByPath(*dnv::vista::sdk::GmodPath::fromShortPath(
            "411.1/C101.31-2",
            dnv::vista::sdk::VIS::instance().gmod(dnv::vista::sdk::VisVersion::v3_11a),
            dnv::vista::sdk::VIS::instance().locations(dnv::vista::sdk::VisVersion::v3_11a))) };
        REQUIRE(leafNode != nullptr);

        qvistools::PmodTreeModel model;
        model.setPmod(std::move(pmod));

        bool found{ false };
        forEachIndex(model, {}, [&model, leafNode, &found](const QModelIndex& index) {
            const auto chain{ model.chainFor(index) };
            if (!chain.empty() && chain.back() == leafNode)
            {
                found = true;
                CHECK(model.rowCount(index) == 0);
            }
        });
        CHECK(found);
    }

    TEST_CASE("parent(index(row, 0, p)) round-trips back to p for every row in the tree")
    {
        auto pmod{ buildPmod("411.1/C101.31-2") };
        REQUIRE(pmod.has_value());

        qvistools::PmodTreeModel model;
        model.setPmod(std::move(pmod));

        checkParentIndexRoundTrip(model, {});
    }

    TEST_CASE("empty model has no rows")
    {
        qvistools::PmodTreeModel model;
        CHECK(model.rowCount({}) == 0);
    }

    TEST_CASE("a tag group on a leaf node appears as a child row and round-trips through parent()")
    {
        const auto localId{ buildLocalId("411.1/C101.31-2", std::nullopt, "temperature") };

        auto result{ viscore::gmod::Pmod::createFromLocalIds(dnv::vista::sdk::VisVersion::v3_11a, { localId }) };
        REQUIRE(result.pmod.has_value());

        const auto* leafNode{ result.pmod->nodeByPath(localId.primaryItem()) };
        REQUIRE(leafNode != nullptr);

        std::unordered_map<const viscore::gmod::PmodNode*, std::vector<std::vector<dnv::vista::sdk::MetadataTag>>>
            tagGroupsByNode;
        tagGroupsByNode[leafNode].push_back(localId.metadataTags());

        qvistools::PmodTreeModel model;
        model.setPmod(std::move(result.pmod), std::move(tagGroupsByNode));

        bool foundTagRow{ false };
        forEachIndex(model, {}, [&model, &foundTagRow](const QModelIndex& index) {
            const auto tagVariant{ model.data(index, qvistools::PmodTreeModel::PmodTagRole) };
            if (tagVariant.isValid())
            {
                foundTagRow = true;
                CHECK(model.rowCount(index) == 0);
            }
        });
        CHECK(foundTagRow);

        checkParentIndexRoundTrip(model, {});
    }

    TEST_CASE("a tag group on an intermediate node of a fused chain stops the fusion and round-trips through parent()")
    {
        const auto localId{ buildLocalId("411.1/C101.31-2", std::nullopt, "temperature") };

        auto result{ viscore::gmod::Pmod::createFromLocalIds(dnv::vista::sdk::VisVersion::v3_11a, { localId }) };
        REQUIRE(result.pmod.has_value());

        const auto* intermediateNode{ result.pmod->nodeByPath(pathFor("411.1")) };
        REQUIRE(intermediateNode != nullptr);

        std::unordered_map<const viscore::gmod::PmodNode*, std::vector<std::vector<dnv::vista::sdk::MetadataTag>>>
            tagGroupsByNode;
        tagGroupsByNode[intermediateNode].push_back(localId.metadataTags());

        qvistools::PmodTreeModel model;
        model.setPmod(std::move(result.pmod), std::move(tagGroupsByNode));

        bool foundIntermediateRow{ false };
        forEachIndex(model, {}, [&model, intermediateNode, &foundIntermediateRow](const QModelIndex& index) {
            const auto chain{ model.chainFor(index) };
            if (!chain.empty() && chain.back() == intermediateNode)
            {
                foundIntermediateRow = true;
            }
        });
        CHECK(foundIntermediateRow);

        checkParentIndexRoundTrip(model, {});
    }

    TEST_CASE("a tagged node that is also a real branch point (two diverging children) round-trips through parent()")
    {
        const auto localIdA{ buildLocalId("411.1/C101.31-1", std::nullopt, "temperature") };
        const auto localIdB{ buildLocalId("411.1/C101.31-2", std::nullopt, "temperature") };

        auto result{ viscore::gmod::Pmod::createFromLocalIds(
            dnv::vista::sdk::VisVersion::v3_11a, { localIdA, localIdB }) };
        REQUIRE(result.pmod.has_value());

        const auto* intermediateNode{ result.pmod->nodeByPath(pathFor("411.1/C101.3")) };
        REQUIRE(intermediateNode != nullptr);
        REQUIRE(intermediateNode->children().size() == 2);

        std::unordered_map<const viscore::gmod::PmodNode*, std::vector<std::vector<dnv::vista::sdk::MetadataTag>>>
            tagGroupsByNode;
        tagGroupsByNode[intermediateNode].push_back(localIdA.metadataTags());

        qvistools::PmodTreeModel model;
        model.setPmod(std::move(result.pmod), std::move(tagGroupsByNode));

        bool foundIntermediateRow{ false };
        forEachIndex(model, {}, [&model, intermediateNode, &foundIntermediateRow](const QModelIndex& index) {
            const auto chain{ model.chainFor(index) };
            if (!chain.empty() && chain.back() == intermediateNode)
            {
                foundIntermediateRow = true;
                CHECK(model.rowCount(index) == 1 + 2); // 1 tag group + 2 diverging children
            }
        });
        CHECK(foundIntermediateRow);

        checkParentIndexRoundTrip(model, {});
    }

    TEST_CASE("parent() round-trips for a SecondaryGroup directly under a node whose own parent fuses upward into it")
    {
        const auto localIdA{ buildLocalId("411.1/C101.31-1", std::nullopt, "temperature") };
        const auto localIdB{ buildLocalId("411.1/C101.3", "511.11-1/C101", "pressure") };

        auto result{ viscore::gmod::Pmod::createFromLocalIds(
            dnv::vista::sdk::VisVersion::v3_11a, { localIdA, localIdB }) };
        REQUIRE(result.pmod.has_value());

        const auto* branchNode{ result.pmod->nodeByPath(pathFor("411.1/C101.3")) };
        REQUIRE(branchNode != nullptr);
        REQUIRE(branchNode->children().size() == 1);

        const auto* secondaryNode{ result.pmod->nodeByPath(*localIdB.secondaryItem()) };
        REQUIRE(secondaryNode != nullptr);

        const QString label{ "for Cylinder (C101.31-1)" };
        std::unordered_set<const viscore::gmod::PmodNode*> secondaryNodes{ secondaryNode };
        std::unordered_map<
            qvistools::PmodTreeModel::SecondaryGroupKey,
            std::vector<std::vector<dnv::vista::sdk::MetadataTag>>,
            qvistools::PmodTreeModel::SecondaryGroupKeyHash>
            tagGroupsBySecondary;
        tagGroupsBySecondary[qvistools::PmodTreeModel::SecondaryGroupKey{ branchNode, label }] = {
            localIdB.metadataTags()
        };

        qvistools::PmodTreeModel model;
        model.setPmod(std::move(result.pmod), {}, std::move(secondaryNodes), std::move(tagGroupsBySecondary));

        bool foundBranchRow{ false };
        forEachIndex(model, {}, [&model, branchNode, &foundBranchRow](const QModelIndex& index) {
            const auto chain{ model.chainFor(index) };
            if (!chain.empty() && chain.back() == branchNode)
            {
                foundBranchRow = true;
                CHECK(model.rowCount(index) == 2); // 1 SecondaryGroup + 1 real child
            }
        });
        CHECK(foundBranchRow);

        checkParentIndexRoundTrip(model, {});
    }

    TEST_CASE("LocalIds with a secondary item are grouped under a SecondaryGroup row and round-trip through parent()")
    {
        const auto localIdA{ buildLocalId("411.1/C101.31-2", "511.11-1/C101", "temperature") };
        const auto localIdB{ buildLocalId("411.1/C101.31-2", "511.11-1/C101", "pressure") };

        auto result{ viscore::gmod::Pmod::createFromLocalIds(
            dnv::vista::sdk::VisVersion::v3_11a, { localIdA, localIdB }) };
        REQUIRE(result.pmod.has_value());

        const auto* primaryNode{ result.pmod->nodeByPath(localIdA.primaryItem()) };
        REQUIRE(primaryNode != nullptr);
        const auto* secondaryNode{ result.pmod->nodeByPath(*localIdA.secondaryItem()) };
        REQUIRE(secondaryNode != nullptr);

        const QString label{ "for Cylinder (C101.31-1)" };
        std::unordered_set<const viscore::gmod::PmodNode*> secondaryNodes{ secondaryNode };
        std::unordered_map<
            qvistools::PmodTreeModel::SecondaryGroupKey,
            std::vector<std::vector<dnv::vista::sdk::MetadataTag>>,
            qvistools::PmodTreeModel::SecondaryGroupKeyHash>
            tagGroupsBySecondary;
        tagGroupsBySecondary[qvistools::PmodTreeModel::SecondaryGroupKey{ primaryNode, label }] = {
            localIdA.metadataTags(), localIdB.metadataTags()
        };

        qvistools::PmodTreeModel model;
        model.setPmod(std::move(result.pmod), {}, std::move(secondaryNodes), std::move(tagGroupsBySecondary));

        bool foundSecondaryGroupRow{ false };
        int tagRowsUnderSecondaryGroup{ 0 };
        forEachIndex(model, {}, [&](const QModelIndex& index) {
            const auto secondaryLabelVariant{ model.data(index, qvistools::PmodTreeModel::PmodSecondaryLabelRole) };
            if (!secondaryLabelVariant.isValid())
            {
                return;
            }
            foundSecondaryGroupRow = true;
            CHECK(secondaryLabelVariant.toString() == label);
            CHECK(model.rowCount(index) == 2);

            for (int row{ 0 }; row < model.rowCount(index); ++row)
            {
                const auto tagChild{ model.index(row, 0, index) };
                REQUIRE(tagChild.isValid());
                CHECK(model.data(tagChild, qvistools::PmodTreeModel::PmodTagRole).isValid());
                ++tagRowsUnderSecondaryGroup;
            }
        });
        CHECK(foundSecondaryGroupRow);
        CHECK(tagRowsUnderSecondaryGroup == 2);

        bool secondaryNodeHasOwnRow{ false };
        forEachIndex(model, {}, [&model, secondaryNode, &secondaryNodeHasOwnRow](const QModelIndex& index) {
            const auto chain{ model.chainFor(index) };
            if (!chain.empty() && chain.back() == secondaryNode)
            {
                secondaryNodeHasOwnRow = true;
            }
        });
        CHECK_FALSE(secondaryNodeHasOwnRow);

        checkParentIndexRoundTrip(model, {});
    }

    TEST_CASE("setShipId appends the ship id to the root row's name and is idempotent")
    {
        auto pmod{ buildPmod("411.1/C101.31-2") };
        REQUIRE(pmod.has_value());

        qvistools::PmodTreeModel model;
        model.setPmod(std::move(pmod));

        CHECK(model.shipId().isEmpty());

        int resetCount{ 0 };
        QObject::connect(&model, &QAbstractItemModel::dataChanged, [&resetCount]() { ++resetCount; });

        model.setShipId(QStringLiteral("IMO1234567"));
        CHECK(model.shipId() == QStringLiteral("IMO1234567"));
        CHECK(resetCount == 1);

        model.setShipId(QStringLiteral("IMO1234567"));
        CHECK(resetCount == 1); // unchanged value: no redundant signal
    }

    TEST_CASE("visibleCategories never reports FunctionSelection or ProductSelection")
    {
        const auto localId{ buildLocalId("411.1/C101.31-2", std::nullopt, "temperature") };

        auto result{ viscore::gmod::Pmod::createFromLocalIds(dnv::vista::sdk::VisVersion::v3_11a, { localId }) };
        REQUIRE(result.pmod.has_value());

        qvistools::PmodTreeModel model;
        model.setPmod(std::move(result.pmod));

        const auto categories{ model.visibleCategories() };
        CHECK_FALSE(categories.empty());
        CHECK(categories.contains(viscore::gmod::NodeCategory::Root));
        CHECK_FALSE(categories.contains(viscore::gmod::NodeCategory::FunctionSelection));
        CHECK_FALSE(categories.contains(viscore::gmod::NodeCategory::ProductSelection));
    }

    TEST_CASE("visibleRowCount counts GMOD node rows only, not tag rows")
    {
        const auto localId{ buildLocalId("411.1/C101.31-2", std::nullopt, "temperature") };

        auto result{ viscore::gmod::Pmod::createFromLocalIds(dnv::vista::sdk::VisVersion::v3_11a, { localId }) };
        REQUIRE(result.pmod.has_value());

        const auto* leafNode{ result.pmod->nodeByPath(localId.primaryItem()) };
        REQUIRE(leafNode != nullptr);

        std::unordered_map<const viscore::gmod::PmodNode*, std::vector<std::vector<dnv::vista::sdk::MetadataTag>>>
            tagGroupsByNode;
        tagGroupsByNode[leafNode].push_back(localId.metadataTags());

        qvistools::PmodTreeModel model;
        model.setPmod(std::move(result.pmod), std::move(tagGroupsByNode));

        std::size_t reachableRows{ 0 };
        forEachIndex(model, {}, [&reachableRows](const QModelIndex&) { ++reachableRows; });

        CHECK(reachableRows == model.visibleRowCount() + 1);
    }

    TEST_CASE("PmodNodeRole is valid on Node rows and invalid on Tag/SecondaryGroup rows")
    {
        const auto localIdA{ buildLocalId("411.1/C101.31-2", "511.11-1/C101", "temperature") };

        auto result{ viscore::gmod::Pmod::createFromLocalIds(dnv::vista::sdk::VisVersion::v3_11a, { localIdA }) };
        REQUIRE(result.pmod.has_value());

        const auto* primaryNode{ result.pmod->nodeByPath(localIdA.primaryItem()) };
        REQUIRE(primaryNode != nullptr);
        const auto* secondaryNode{ result.pmod->nodeByPath(*localIdA.secondaryItem()) };
        REQUIRE(secondaryNode != nullptr);

        const QString label{ "for Cylinder (C101.31-1)" };
        std::unordered_set<const viscore::gmod::PmodNode*> secondaryNodes{ secondaryNode };
        std::unordered_map<
            qvistools::PmodTreeModel::SecondaryGroupKey,
            std::vector<std::vector<dnv::vista::sdk::MetadataTag>>,
            qvistools::PmodTreeModel::SecondaryGroupKeyHash>
            tagGroupsBySecondary;
        tagGroupsBySecondary[qvistools::PmodTreeModel::SecondaryGroupKey{ primaryNode, label }] = {
            localIdA.metadataTags()
        };

        qvistools::PmodTreeModel model;
        model.setPmod(std::move(result.pmod), {}, std::move(secondaryNodes), std::move(tagGroupsBySecondary));

        bool checkedNode{ false };
        bool checkedSecondaryGroup{ false };
        bool checkedTag{ false };
        forEachIndex(model, {}, [&](const QModelIndex& index) {
            const auto nodeVariant{ model.data(index, qvistools::PmodTreeModel::PmodNodeRole) };
            const auto secondaryLabelVariant{ model.data(index, qvistools::PmodTreeModel::PmodSecondaryLabelRole) };
            const auto tagVariant{ model.data(index, qvistools::PmodTreeModel::PmodTagRole) };

            if (secondaryLabelVariant.isValid())
            {
                checkedSecondaryGroup = true;
                CHECK_FALSE(nodeVariant.isValid());
            }
            else if (tagVariant.isValid())
            {
                checkedTag = true;
                CHECK_FALSE(nodeVariant.isValid());
            }
            else
            {
                checkedNode = true;
                CHECK(nodeVariant.isValid());
            }
        });
        CHECK(checkedNode);
        CHECK(checkedSecondaryGroup);
        CHECK(checkedTag);
    }

    TEST_CASE("hasChildren reflects rowCount for Node (with and without tags), Tag, and SecondaryGroup rows")
    {
        const auto localIdA{ buildLocalId("411.1/C101.31-2", "511.11-1/C101", "temperature") };

        auto result{ viscore::gmod::Pmod::createFromLocalIds(dnv::vista::sdk::VisVersion::v3_11a, { localIdA }) };
        REQUIRE(result.pmod.has_value());

        const auto* leafNode{ result.pmod->nodeByPath(localIdA.primaryItem()) };
        REQUIRE(leafNode != nullptr);
        const auto* secondaryNode{ result.pmod->nodeByPath(*localIdA.secondaryItem()) };
        REQUIRE(secondaryNode != nullptr);

        std::unordered_map<const viscore::gmod::PmodNode*, std::vector<std::vector<dnv::vista::sdk::MetadataTag>>>
            tagGroupsByNode;
        tagGroupsByNode[leafNode].push_back(localIdA.metadataTags());

        const QString label{ "for Cylinder (C101.31-1)" };
        std::unordered_set<const viscore::gmod::PmodNode*> secondaryNodes{ secondaryNode };
        std::unordered_map<
            qvistools::PmodTreeModel::SecondaryGroupKey,
            std::vector<std::vector<dnv::vista::sdk::MetadataTag>>,
            qvistools::PmodTreeModel::SecondaryGroupKeyHash>
            tagGroupsBySecondary;
        tagGroupsBySecondary[qvistools::PmodTreeModel::SecondaryGroupKey{ leafNode, label }] = {
            localIdA.metadataTags()
        };

        qvistools::PmodTreeModel model;
        model.setPmod(
            std::move(result.pmod),
            std::move(tagGroupsByNode),
            std::move(secondaryNodes),
            std::move(tagGroupsBySecondary));

        bool checkedNodeWithTags{ false };
        bool checkedNodeWithoutTags{ false };
        bool checkedTag{ false };
        bool checkedSecondaryGroup{ false };

        forEachIndex(model, {}, [&](const QModelIndex& index) {
            CHECK(model.hasChildren(index) == (model.rowCount(index) > 0));

            const auto secondaryLabelVariant{ model.data(index, qvistools::PmodTreeModel::PmodSecondaryLabelRole) };
            const auto tagVariant{ model.data(index, qvistools::PmodTreeModel::PmodTagRole) };
            const auto chain{ model.chainFor(index) };

            if (secondaryLabelVariant.isValid())
            {
                checkedSecondaryGroup = true;
                CHECK(model.hasChildren(index));
            }
            else if (tagVariant.isValid())
            {
                checkedTag = true;
                CHECK_FALSE(model.hasChildren(index));
            }
            else if (!chain.empty() && chain.back() == leafNode)
            {
                checkedNodeWithTags = true;
                CHECK(model.hasChildren(index));
            }
            else if (!chain.empty() && model.rowCount(index) == 0)
            {
                checkedNodeWithoutTags = true;
            }
        });

        CHECK(checkedNodeWithTags);
        CHECK(checkedTag);
        CHECK(checkedSecondaryGroup);
        CHECK(checkedNodeWithoutTags);
    }

    TEST_CASE("isHiddenNode does not hide a secondary-only-flagged node whose descendant carries tags")
    {
        const auto localIdA{ buildLocalId("411.1/C101.31-1", std::nullopt, "temperature") };

        auto result{ viscore::gmod::Pmod::createFromLocalIds(dnv::vista::sdk::VisVersion::v3_11a, { localIdA }) };
        REQUIRE(result.pmod.has_value());

        const auto* secondaryAncestor{ result.pmod->nodeByPath(pathFor("411.1")) };
        REQUIRE(secondaryAncestor != nullptr);
        const auto* taggedDescendant{ result.pmod->nodeByPath(localIdA.primaryItem()) };
        REQUIRE(taggedDescendant != nullptr);

        std::unordered_map<const viscore::gmod::PmodNode*, std::vector<std::vector<dnv::vista::sdk::MetadataTag>>>
            tagGroupsByNode;
        tagGroupsByNode[taggedDescendant].push_back(localIdA.metadataTags());

        std::unordered_set<const viscore::gmod::PmodNode*> secondaryNodes{ secondaryAncestor };

        qvistools::PmodTreeModel model;
        model.setPmod(std::move(result.pmod), std::move(tagGroupsByNode), std::move(secondaryNodes));

        bool secondaryAncestorIsVisible{ false };
        forEachIndex(model, {}, [&model, secondaryAncestor, &secondaryAncestorIsVisible](const QModelIndex& index) {
            const auto chain{ model.chainFor(index) };
            if (std::find(chain.begin(), chain.end(), secondaryAncestor) != chain.end())
            {
                secondaryAncestorIsVisible = true;
            }
        });
        CHECK(secondaryAncestorIsVisible);

        checkParentIndexRoundTrip(model, {});
    }

    TEST_CASE("setPmod(nullopt) resets the model to an empty state")
    {
        auto pmod{ buildPmod("411.1/C101.31-2") };
        REQUIRE(pmod.has_value());

        qvistools::PmodTreeModel model;
        model.setPmod(std::move(pmod));
        REQUIRE(model.rowCount({}) == 1);

        model.setPmod(std::nullopt);

        CHECK(model.rowCount({}) == 0);
        CHECK(model.visibleCategories().empty());
        CHECK(model.visibleRowCount() == 0);
        CHECK_FALSE(model.index(0, 0, {}).isValid());
    }

    TEST_CASE("two distinct SecondaryGroupKey labels under the same primary node produce two distinct rows")
    {
        const auto localIdA{ buildLocalId("411.1/C101.31-2", "511.11-1/C101", "temperature") };
        const auto localIdB{ buildLocalId("411.1/C101.31-2", "511.11-2/C101", "temperature") };

        auto result{ viscore::gmod::Pmod::createFromLocalIds(
            dnv::vista::sdk::VisVersion::v3_11a, { localIdA, localIdB }) };
        REQUIRE(result.pmod.has_value());

        const auto* primaryNode{ result.pmod->nodeByPath(localIdA.primaryItem()) };
        REQUIRE(primaryNode != nullptr);
        const auto* secondaryNodeA{ result.pmod->nodeByPath(*localIdA.secondaryItem()) };
        REQUIRE(secondaryNodeA != nullptr);
        const auto* secondaryNodeB{ result.pmod->nodeByPath(*localIdB.secondaryItem()) };
        REQUIRE(secondaryNodeB != nullptr);

        const QString labelA{ "for Cylinder (C101.31-1)" };
        const QString labelB{ "for Cylinder (C101.31-2)" };
        std::unordered_set<const viscore::gmod::PmodNode*> secondaryNodes{ secondaryNodeA, secondaryNodeB };
        std::unordered_map<
            qvistools::PmodTreeModel::SecondaryGroupKey,
            std::vector<std::vector<dnv::vista::sdk::MetadataTag>>,
            qvistools::PmodTreeModel::SecondaryGroupKeyHash>
            tagGroupsBySecondary;
        tagGroupsBySecondary[qvistools::PmodTreeModel::SecondaryGroupKey{ primaryNode, labelA }] = {
            localIdA.metadataTags()
        };
        tagGroupsBySecondary[qvistools::PmodTreeModel::SecondaryGroupKey{ primaryNode, labelB }] = {
            localIdB.metadataTags()
        };

        qvistools::PmodTreeModel model;
        model.setPmod(std::move(result.pmod), {}, std::move(secondaryNodes), std::move(tagGroupsBySecondary));

        std::vector<QString> foundLabels;
        forEachIndex(model, {}, [&](const QModelIndex& index) {
            const auto secondaryLabelVariant{ model.data(index, qvistools::PmodTreeModel::PmodSecondaryLabelRole) };
            if (secondaryLabelVariant.isValid())
            {
                foundLabels.push_back(secondaryLabelVariant.toString());
            }
        });

        REQUIRE(foundLabels.size() == 2);
        CHECK(foundLabels[0] != foundLabels[1]);
        CHECK((std::find(foundLabels.begin(), foundLabels.end(), labelA) != foundLabels.end()));
        CHECK((std::find(foundLabels.begin(), foundLabels.end(), labelB) != foundLabels.end()));

        checkParentIndexRoundTrip(model, {});
    }
}
