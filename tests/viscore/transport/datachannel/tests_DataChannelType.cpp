#include <viscore/transport/datachannel/DataChannelType.h>

#include <doctest/doctest.h>

#include <limits>

TEST_SUITE("DataChannelType")
{
    TEST_CASE("buildDataChannelType builds a valid DataChannelType from the minimal required fields")
    {
        const viscore::datachannel::DataChannelTypeFields fields{ .type = "Inst",
                                                                  .updateCycle = std::nullopt,
                                                                  .calculationPeriod = std::nullopt };

        const auto result{ viscore::datachannel::buildDataChannelType(fields) };

        REQUIRE(result.dataChannelType.has_value());
        CHECK_FALSE(result.errors.hasErrors());
        CHECK(result.dataChannelType->type() == "Inst");
        CHECK_FALSE(result.dataChannelType->isAlert());
    }

    TEST_CASE("buildDataChannelType reports an error for an unrecognized type")
    {
        const viscore::datachannel::DataChannelTypeFields fields{ .type = "NotAType",
                                                                  .updateCycle = std::nullopt,
                                                                  .calculationPeriod = std::nullopt };

        const auto result{ viscore::datachannel::buildDataChannelType(fields) };

        CHECK_FALSE(result.dataChannelType.has_value());
        REQUIRE(result.errors.hasErrors());
        CHECK(result.errors.hasErrorType(viscore::datachannel::DataChannelTypeBuildErrorType::VALIDATION_ERROR));
    }

    TEST_CASE("buildDataChannelType recognizes the Alert type")
    {
        const viscore::datachannel::DataChannelTypeFields fields{ .type = "Alert",
                                                                  .updateCycle = std::nullopt,
                                                                  .calculationPeriod = std::nullopt };

        const auto result{ viscore::datachannel::buildDataChannelType(fields) };

        REQUIRE(result.dataChannelType.has_value());
        CHECK(result.dataChannelType->isAlert());
    }

    TEST_CASE("buildDataChannelType includes optional update cycle and calculation period when provided")
    {
        const viscore::datachannel::DataChannelTypeFields fields{ .type = "Inst",
                                                                  .updateCycle = 1.0,
                                                                  .calculationPeriod = 2.0 };

        const auto result{ viscore::datachannel::buildDataChannelType(fields) };

        REQUIRE(result.dataChannelType.has_value());
        REQUIRE(result.dataChannelType->updateCycle().has_value());
        CHECK(*result.dataChannelType->updateCycle() == 1.0);
        REQUIRE(result.dataChannelType->calculationPeriod().has_value());
        CHECK(*result.dataChannelType->calculationPeriod() == 2.0);
    }

    TEST_CASE("buildDataChannelType reports an error for a negative update cycle")
    {
        const viscore::datachannel::DataChannelTypeFields fields{ .type = "Inst",
                                                                  .updateCycle = -1.0,
                                                                  .calculationPeriod = std::nullopt };

        const auto result{ viscore::datachannel::buildDataChannelType(fields) };

        CHECK_FALSE(result.dataChannelType.has_value());
        REQUIRE(result.errors.hasErrors());
    }

    TEST_CASE("buildDataChannelType reports an error for a negative calculation period")
    {
        const viscore::datachannel::DataChannelTypeFields fields{ .type = "Inst",
                                                                  .updateCycle = std::nullopt,
                                                                  .calculationPeriod = -1.0 };

        const auto result{ viscore::datachannel::buildDataChannelType(fields) };

        CHECK_FALSE(result.dataChannelType.has_value());
        REQUIRE(result.errors.hasErrors());
    }

    TEST_CASE("buildDataChannelType reports an error for an empty type")
    {
        const viscore::datachannel::DataChannelTypeFields fields{ .type = "   ",
                                                                  .updateCycle = std::nullopt,
                                                                  .calculationPeriod = std::nullopt };

        const auto result{ viscore::datachannel::buildDataChannelType(fields) };

        CHECK_FALSE(result.dataChannelType.has_value());
        REQUIRE(result.errors.hasErrors());
        CHECK(result.errors.hasErrorType(viscore::datachannel::DataChannelTypeBuildErrorType::INVALID_TYPE));
    }

    TEST_CASE("buildDataChannelType rejects a non-finite update cycle")
    {
        const viscore::datachannel::DataChannelTypeFields fields{
            .type = "Inst", .updateCycle = std::numeric_limits<double>::quiet_NaN(), .calculationPeriod = std::nullopt
        };

        const auto result{ viscore::datachannel::buildDataChannelType(fields) };

        CHECK_FALSE(result.dataChannelType.has_value());
        REQUIRE(result.errors.hasErrors());
        CHECK(result.errors.hasErrorType(viscore::datachannel::DataChannelTypeBuildErrorType::INVALID_UPDATE_CYCLE));
    }

    TEST_CASE("buildDataChannelType rejects a non-finite calculation period")
    {
        const viscore::datachannel::DataChannelTypeFields fields{
            .type = "Inst", .updateCycle = std::nullopt, .calculationPeriod = std::numeric_limits<double>::infinity()
        };

        const auto result{ viscore::datachannel::buildDataChannelType(fields) };

        CHECK_FALSE(result.dataChannelType.has_value());
        REQUIRE(result.errors.hasErrors());
        CHECK(result.errors.hasErrorType(
            viscore::datachannel::DataChannelTypeBuildErrorType::INVALID_CALCULATION_PERIOD));
    }
}
