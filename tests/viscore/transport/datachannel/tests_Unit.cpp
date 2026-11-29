#include <viscore/transport/datachannel/Unit.h>

#include <doctest/doctest.h>

TEST_SUITE("Unit")
{
    TEST_CASE("buildUnit builds a valid Unit from the minimal required fields")
    {
        const viscore::datachannel::UnitFields fields{ .unitSymbol = "degC",
                                                       .quantityName = std::nullopt,
                                                       .customElements = std::nullopt };

        const auto result{ viscore::datachannel::buildUnit(fields) };

        REQUIRE(result.unit.has_value());
        CHECK_FALSE(result.errors.hasErrors());
        CHECK(result.unit->unitSymbol() == "degC");
        CHECK_FALSE(result.unit->quantityName().has_value());
    }

    TEST_CASE("buildUnit reports an error for an empty unit symbol")
    {
        const viscore::datachannel::UnitFields fields{ .unitSymbol = "   ",
                                                       .quantityName = std::nullopt,
                                                       .customElements = std::nullopt };

        const auto result{ viscore::datachannel::buildUnit(fields) };

        CHECK_FALSE(result.unit.has_value());
        REQUIRE(result.errors.hasErrors());
        CHECK(result.errors.hasErrorType(viscore::datachannel::UnitBuildErrorType::INVALID_UNIT_SYMBOL));
    }

    TEST_CASE("buildUnit includes an optional quantity name when provided")
    {
        const viscore::datachannel::UnitFields fields{ .unitSymbol = "degC",
                                                       .quantityName = "Temperature",
                                                       .customElements = std::nullopt };

        const auto result{ viscore::datachannel::buildUnit(fields) };

        REQUIRE(result.unit.has_value());
        REQUIRE(result.unit->quantityName().has_value());
        CHECK(*result.unit->quantityName() == "Temperature");
    }

    TEST_CASE("buildUnit treats an empty quantity name as absent")
    {
        const viscore::datachannel::UnitFields fields{ .unitSymbol = "degC",
                                                       .quantityName = "",
                                                       .customElements = std::nullopt };

        const auto result{ viscore::datachannel::buildUnit(fields) };

        REQUIRE(result.unit.has_value());
        CHECK_FALSE(result.unit->quantityName().has_value());
    }

    TEST_CASE("buildUnit includes custom elements when provided")
    {
        auto customElements{ dnv::vista::sdk::transport::serialization::json::SerializableDocument::object() };
        customElements.set(
            "vendorField",
            dnv::vista::sdk::transport::serialization::json::SerializableDocument{ std::string{ "vendorValue" } });

        const viscore::datachannel::UnitFields fields{ .unitSymbol = "degC",
                                                       .quantityName = std::nullopt,
                                                       .customElements = customElements };

        const auto result{ viscore::datachannel::buildUnit(fields) };

        REQUIRE(result.unit.has_value());
        REQUIRE(result.unit->customElements().has_value());
        CHECK(result.unit->customElements()->find("vendorField")->asString() == "vendorValue");
    }
}
