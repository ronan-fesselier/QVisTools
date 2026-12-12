#include <viscore/gmod/Pmod.h>

#include <viscore/id/LocalId.h>

#include <dnv/vista/sdk/core/GmodPath.h>
#include <dnv/vista/sdk/core/LocalId.h>
#include <dnv/vista/sdk/core/LocalIdBuilder.h>
#include <dnv/vista/sdk/core/VIS.h>

#include <doctest/doctest.h>

TEST_SUITE("Pmod")
{
    TEST_CASE("createFromPaths fails with EMPTY_INPUT when given no paths")
    {
        const auto result{ viscore::gmod::Pmod::createFromPaths(dnv::vista::sdk::VisVersion::v3_11a, {}) };

        CHECK_FALSE(result.pmod.has_value());
        REQUIRE(result.errors.hasErrors());
        CHECK(result.errors.hasErrorType(viscore::gmod::PmodBuildErrorType::EMPTY_INPUT));
    }

    TEST_CASE("createFromPaths builds a single branch for a single path")
    {
        const auto& vis{ dnv::vista::sdk::VIS::instance() };
        const auto& gmod{ vis.gmod(dnv::vista::sdk::VisVersion::v3_11a) };
        const auto& locations{ vis.locations(dnv::vista::sdk::VisVersion::v3_11a) };

        const auto path{ dnv::vista::sdk::GmodPath::fromShortPath("411.1/C101.31-2", gmod, locations) };
        REQUIRE(path.has_value());

        const auto result{ viscore::gmod::Pmod::createFromPaths(dnv::vista::sdk::VisVersion::v3_11a, { *path }) };

        REQUIRE(result.pmod.has_value());
        CHECK_FALSE(result.errors.hasErrors());

        const auto& pmod{ *result.pmod };
        CHECK(pmod.rootNode().node().code() == "VE");
        CHECK(pmod.rootNode().parent() == nullptr);
        CHECK(pmod.numNodes() == path->length());
        CHECK(pmod.maxDepth() == path->length() - 1);

        const auto* leaf{ pmod.nodeByPath(*path) };
        REQUIRE(leaf != nullptr);
        CHECK(leaf->node().code() == path->node().code());
        CHECK(leaf->pathString() == path->toFullPathString());
    }

    TEST_CASE("createFromPaths shares the common prefix of two paths")
    {
        const auto& vis{ dnv::vista::sdk::VIS::instance() };
        const auto& gmod{ vis.gmod(dnv::vista::sdk::VisVersion::v3_11a) };
        const auto& locations{ vis.locations(dnv::vista::sdk::VisVersion::v3_11a) };

        const auto pathA{ dnv::vista::sdk::GmodPath::fromShortPath("411.1/C101.31-2", gmod, locations) };
        const auto pathB{ dnv::vista::sdk::GmodPath::fromShortPath("411.1/C101.62/S205", gmod, locations) };
        REQUIRE(pathA.has_value());
        REQUIRE(pathB.has_value());

        const auto result{ viscore::gmod::Pmod::createFromPaths(
            dnv::vista::sdk::VisVersion::v3_11a, { *pathA, *pathB }) };

        REQUIRE(result.pmod.has_value());
        const auto& pmod{ *result.pmod };

        const auto* leafA{ pmod.nodeByPath(*pathA) };
        const auto* leafB{ pmod.nodeByPath(*pathB) };
        REQUIRE(leafA != nullptr);
        REQUIRE(leafB != nullptr);
        CHECK(leafA != leafB);

        const auto* ancestorA{ leafA };
        while (ancestorA->node().code() != "411.1")
        {
            ancestorA = ancestorA->parent();
            REQUIRE(ancestorA != nullptr);
        }
        const auto* ancestorB{ leafB };
        while (ancestorB->node().code() != "411.1")
        {
            ancestorB = ancestorB->parent();
            REQUIRE(ancestorB != nullptr);
        }
        CHECK(ancestorA == ancestorB);

        CHECK(pmod.numNodes() < pathA->length() + pathB->length());
    }

    TEST_CASE("createFromPaths produces two branches for two paths diverging at the root")
    {
        const auto& vis{ dnv::vista::sdk::VIS::instance() };
        const auto& gmod{ vis.gmod(dnv::vista::sdk::VisVersion::v3_11a) };
        const auto& locations{ vis.locations(dnv::vista::sdk::VisVersion::v3_11a) };

        const auto pathA{ dnv::vista::sdk::GmodPath::fromShortPath("411.1/C101.31-2", gmod, locations) };
        const auto pathB{ dnv::vista::sdk::GmodPath::fromShortPath("621.21/S90.3", gmod, locations) };
        REQUIRE(pathA.has_value());
        REQUIRE(pathB.has_value());

        const auto result{ viscore::gmod::Pmod::createFromPaths(
            dnv::vista::sdk::VisVersion::v3_11a, { *pathA, *pathB }) };

        REQUIRE(result.pmod.has_value());
        const auto& pmod{ *result.pmod };

        CHECK(pmod.rootNode().children().size() == 2);
        CHECK(pmod.numNodes() == pathA->length() + pathB->length() - 1); // -1: VE is shared
    }

    TEST_CASE("nodesByCode returns the root node for VE")
    {
        const auto& vis{ dnv::vista::sdk::VIS::instance() };
        const auto& gmod{ vis.gmod(dnv::vista::sdk::VisVersion::v3_11a) };
        const auto& locations{ vis.locations(dnv::vista::sdk::VisVersion::v3_11a) };

        const auto path{ dnv::vista::sdk::GmodPath::fromShortPath("411.1/C101.31-2", gmod, locations) };
        REQUIRE(path.has_value());

        const auto result{ viscore::gmod::Pmod::createFromPaths(dnv::vista::sdk::VisVersion::v3_11a, { *path }) };
        REQUIRE(result.pmod.has_value());

        const auto nodes{ result.pmod->nodesByCode("VE") };
        REQUIRE(nodes.size() == 1);
        CHECK(nodes.front() == &result.pmod->rootNode());
    }

    TEST_CASE("createFromLocalIds fails with EMPTY_INPUT when given no LocalIds")
    {
        const auto result{ viscore::gmod::Pmod::createFromLocalIds(dnv::vista::sdk::VisVersion::v3_11a, {}) };

        CHECK_FALSE(result.pmod.has_value());
        REQUIRE(result.errors.hasErrors());
        CHECK(result.errors.hasErrorType(viscore::gmod::PmodBuildErrorType::EMPTY_INPUT));
    }

    TEST_CASE("createFromLocalIds builds a Pmod from a LocalId's primary item")
    {
        const auto& vis{ dnv::vista::sdk::VIS::instance() };
        const auto& gmod{ vis.gmod(dnv::vista::sdk::VisVersion::v3_11a) };
        const auto& locations{ vis.locations(dnv::vista::sdk::VisVersion::v3_11a) };

        const auto primaryItem{ dnv::vista::sdk::GmodPath::fromShortPath("411.1/C101.31-2", gmod, locations) };
        REQUIRE(primaryItem.has_value());

        const auto builderResult{ viscore::id::buildLocalIdBuilder(
            dnv::vista::sdk::VisVersion::v3_11a,
            primaryItem,
            std::nullopt,
            { { dnv::vista::sdk::CodebookName::Quantity, "temperature" } },
            false) };
        REQUIRE(builderResult.builder.has_value());

        const auto localId{ builderResult.builder->build() };

        const auto result{ viscore::gmod::Pmod::createFromLocalIds(dnv::vista::sdk::VisVersion::v3_11a, { localId }) };

        REQUIRE(result.pmod.has_value());
        CHECK_FALSE(result.errors.hasErrors());

        const auto& pmod{ *result.pmod };
        const auto* leaf{ pmod.nodeByPath(localId.primaryItem()) };
        REQUIRE(leaf != nullptr);
        CHECK(leaf->node().code() == localId.primaryItem().node().code());
    }
}
