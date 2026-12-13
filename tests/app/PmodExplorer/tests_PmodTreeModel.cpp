#include <app/PmodExplorer/PmodTreeModel.h>

#include <viscore/gmod/NodeCategory.h>
#include <viscore/gmod/Pmod.h>

#include <dnv/vista/sdk/core/GmodPath.h>
#include <dnv/vista/sdk/core/VIS.h>

#include <doctest/doctest.h>

#include <functional>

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

        std::function<void(const QModelIndex&)> check{ [&model, &check](const QModelIndex& parent) {
            for (int row{ 0 }; row < model.rowCount(parent); ++row)
            {
                const auto child{ model.index(row, 0, parent) };
                REQUIRE(child.isValid());
                CHECK(model.parent(child) == parent);
                check(child);
            }
        } };
        check({});
    }

    TEST_CASE("empty model has no rows")
    {
        qvistools::PmodTreeModel model;
        CHECK(model.rowCount({}) == 0);
    }
}
