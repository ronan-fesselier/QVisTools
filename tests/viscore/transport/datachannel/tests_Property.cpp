#include <viscore/transport/datachannel/Property.h>

#include <doctest/doctest.h>

TEST_SUITE("Property")
{
    TEST_CASE("buildProperty builds a valid Property for a non-decimal, non-alert type")
    {
        const viscore::datachannel::PropertyFields fields{
            .dataChannelType = dnv::vista::sdk::transport::datachannel::DataChannelType{ "Inst" },
            .format = dnv::vista::sdk::transport::datachannel::Format{ "String" },
            .range = std::nullopt,
            .unit = std::nullopt,
            .qualityCoding = std::nullopt,
            .alertPriority = std::nullopt,
            .name = std::nullopt,
            .remarks = std::nullopt,
            .customProperties = std::nullopt
        };

        const auto result{ viscore::datachannel::buildProperty(fields) };

        REQUIRE(result.property.has_value());
        CHECK_FALSE(result.errors.hasErrors());
    }

    TEST_CASE("buildProperty reports an error when Range is missing for a Decimal format")
    {
        const viscore::datachannel::PropertyFields fields{
            .dataChannelType = dnv::vista::sdk::transport::datachannel::DataChannelType{ "Inst" },
            .format = dnv::vista::sdk::transport::datachannel::Format{ "Decimal" },
            .range = std::nullopt,
            .unit = dnv::vista::sdk::transport::datachannel::Unit{ "degC" },
            .qualityCoding = std::nullopt,
            .alertPriority = std::nullopt,
            .name = std::nullopt,
            .remarks = std::nullopt,
            .customProperties = std::nullopt
        };

        const auto result{ viscore::datachannel::buildProperty(fields) };

        CHECK_FALSE(result.property.has_value());
        REQUIRE(result.errors.hasErrors());
        CHECK(result.errors.hasErrorType(viscore::datachannel::PropertyBuildErrorType::MISSING_RANGE_FOR_DECIMAL));
    }

    TEST_CASE("buildProperty reports an error when Unit is missing for a Decimal format")
    {
        const viscore::datachannel::PropertyFields fields{
            .dataChannelType = dnv::vista::sdk::transport::datachannel::DataChannelType{ "Inst" },
            .format = dnv::vista::sdk::transport::datachannel::Format{ "Decimal" },
            .range = dnv::vista::sdk::transport::datachannel::Range{ 0.0, 150.0 },
            .unit = std::nullopt,
            .qualityCoding = std::nullopt,
            .alertPriority = std::nullopt,
            .name = std::nullopt,
            .remarks = std::nullopt,
            .customProperties = std::nullopt
        };

        const auto result{ viscore::datachannel::buildProperty(fields) };

        CHECK_FALSE(result.property.has_value());
        REQUIRE(result.errors.hasErrors());
        CHECK(result.errors.hasErrorType(viscore::datachannel::PropertyBuildErrorType::MISSING_UNIT_FOR_DECIMAL));
    }

    TEST_CASE("buildProperty builds a valid Property for Decimal format with Range and Unit")
    {
        const viscore::datachannel::PropertyFields fields{
            .dataChannelType = dnv::vista::sdk::transport::datachannel::DataChannelType{ "Inst" },
            .format = dnv::vista::sdk::transport::datachannel::Format{ "Decimal" },
            .range = dnv::vista::sdk::transport::datachannel::Range{ 0.0, 150.0 },
            .unit = dnv::vista::sdk::transport::datachannel::Unit{ "degC" },
            .qualityCoding = std::nullopt,
            .alertPriority = std::nullopt,
            .name = std::nullopt,
            .remarks = std::nullopt,
            .customProperties = std::nullopt
        };

        const auto result{ viscore::datachannel::buildProperty(fields) };

        REQUIRE(result.property.has_value());
        CHECK_FALSE(result.errors.hasErrors());
    }

    TEST_CASE("buildProperty reports an error when AlertPriority is missing for an Alert type")
    {
        const viscore::datachannel::PropertyFields fields{
            .dataChannelType = dnv::vista::sdk::transport::datachannel::DataChannelType{ "Alert" },
            .format = dnv::vista::sdk::transport::datachannel::Format{ "String" },
            .range = std::nullopt,
            .unit = std::nullopt,
            .qualityCoding = std::nullopt,
            .alertPriority = std::nullopt,
            .name = std::nullopt,
            .remarks = std::nullopt,
            .customProperties = std::nullopt
        };

        const auto result{ viscore::datachannel::buildProperty(fields) };

        CHECK_FALSE(result.property.has_value());
        REQUIRE(result.errors.hasErrors());
        CHECK(
            result.errors.hasErrorType(viscore::datachannel::PropertyBuildErrorType::MISSING_ALERT_PRIORITY_FOR_ALERT));
    }

    TEST_CASE("buildProperty builds a valid Property for an Alert type with AlertPriority")
    {
        const viscore::datachannel::PropertyFields fields{
            .dataChannelType = dnv::vista::sdk::transport::datachannel::DataChannelType{ "Alert" },
            .format = dnv::vista::sdk::transport::datachannel::Format{ "String" },
            .range = std::nullopt,
            .unit = std::nullopt,
            .qualityCoding = std::nullopt,
            .alertPriority = "Warning",
            .name = std::nullopt,
            .remarks = std::nullopt,
            .customProperties = std::nullopt
        };

        const auto result{ viscore::datachannel::buildProperty(fields) };

        REQUIRE(result.property.has_value());
        CHECK_FALSE(result.errors.hasErrors());
    }

    TEST_CASE("buildProperty includes custom properties when provided")
    {
        auto customProperties{ dnv::vista::sdk::transport::serialization::json::SerializableDocument::object() };
        customProperties.set(
            "vendorField",
            dnv::vista::sdk::transport::serialization::json::SerializableDocument{ std::string{ "vendorValue" } });

        const viscore::datachannel::PropertyFields fields{
            .dataChannelType = dnv::vista::sdk::transport::datachannel::DataChannelType{ "Inst" },
            .format = dnv::vista::sdk::transport::datachannel::Format{ "String" },
            .range = std::nullopt,
            .unit = std::nullopt,
            .qualityCoding = std::nullopt,
            .alertPriority = std::nullopt,
            .name = std::nullopt,
            .remarks = std::nullopt,
            .customProperties = customProperties
        };

        const auto result{ viscore::datachannel::buildProperty(fields) };

        REQUIRE(result.property.has_value());
        REQUIRE(result.property->customProperties().has_value());
        CHECK(result.property->customProperties()->find("vendorField")->asString() == "vendorValue");
    }
}
