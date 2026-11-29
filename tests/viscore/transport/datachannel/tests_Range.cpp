#include <viscore/transport/datachannel/Range.h>

#include <doctest/doctest.h>

#include <limits>

TEST_SUITE("Range")
{
    TEST_CASE("buildRange builds a valid Range when low is less than high")
    {
        const viscore::datachannel::RangeFields fields{ .low = 0.0, .high = 150.0 };

        const auto result{ viscore::datachannel::buildRange(fields) };

        REQUIRE(result.range.has_value());
        CHECK_FALSE(result.errors.hasErrors());
        CHECK(result.range->low() == 0.0);
        CHECK(result.range->high() == 150.0);
    }

    TEST_CASE("buildRange reports an error when low is greater than high")
    {
        const viscore::datachannel::RangeFields fields{ .low = 150.0, .high = 0.0 };

        const auto result{ viscore::datachannel::buildRange(fields) };

        CHECK_FALSE(result.range.has_value());
        REQUIRE(result.errors.hasErrors());
        CHECK(result.errors.hasErrorType(viscore::datachannel::RangeBuildErrorType::LOW_GREATER_THAN_HIGH));
    }

    TEST_CASE("buildRange builds a valid Range when low equals high")
    {
        const viscore::datachannel::RangeFields fields{ .low = 42.0, .high = 42.0 };

        const auto result{ viscore::datachannel::buildRange(fields) };

        REQUIRE(result.range.has_value());
        CHECK_FALSE(result.errors.hasErrors());
    }

    TEST_CASE("buildRange rejects NaN bounds")
    {
        const viscore::datachannel::RangeFields fields{ .low = std::numeric_limits<double>::quiet_NaN(), .high = 0.0 };

        const auto result{ viscore::datachannel::buildRange(fields) };

        CHECK_FALSE(result.range.has_value());
        REQUIRE(result.errors.hasErrors());
        CHECK(result.errors.hasErrorType(viscore::datachannel::RangeBuildErrorType::INVALID_BOUND));
    }

    TEST_CASE("buildRange rejects infinite bounds")
    {
        const viscore::datachannel::RangeFields fields{ .low = 0.0, .high = std::numeric_limits<double>::infinity() };

        const auto result{ viscore::datachannel::buildRange(fields) };

        CHECK_FALSE(result.range.has_value());
        REQUIRE(result.errors.hasErrors());
        CHECK(result.errors.hasErrorType(viscore::datachannel::RangeBuildErrorType::INVALID_BOUND));
    }
}
