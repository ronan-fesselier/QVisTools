#include <viscore/transport/datachannel/Format.h>

#include <doctest/doctest.h>

TEST_SUITE("Format")
{
    TEST_CASE("buildFormat builds a valid Format from the minimal required fields")
    {
        const viscore::datachannel::FormatFields fields{ .type = "String", .restriction = std::nullopt };

        const auto result{ viscore::datachannel::buildFormat(fields) };

        REQUIRE(result.format.has_value());
        CHECK_FALSE(result.errors.hasErrors());
        CHECK(result.format->type() == "String");
        CHECK_FALSE(result.format->restriction().has_value());
    }

    TEST_CASE("buildFormat reports an error for an empty type")
    {
        const viscore::datachannel::FormatFields fields{ .type = "   ", .restriction = std::nullopt };

        const auto result{ viscore::datachannel::buildFormat(fields) };

        CHECK_FALSE(result.format.has_value());
        REQUIRE(result.errors.hasErrors());
        CHECK(result.errors.hasErrorType(viscore::datachannel::FormatBuildErrorType::INVALID_TYPE));
    }

    TEST_CASE("buildFormat reports an error for an unrecognized type")
    {
        const viscore::datachannel::FormatFields fields{ .type = "NotAFormat", .restriction = std::nullopt };

        const auto result{ viscore::datachannel::buildFormat(fields) };

        CHECK_FALSE(result.format.has_value());
        REQUIRE(result.errors.hasErrors());
        CHECK(result.errors.hasErrorType(viscore::datachannel::FormatBuildErrorType::VALIDATION_ERROR));
    }

    TEST_CASE("buildFormat includes an optional restriction when provided")
    {
        const dnv::vista::sdk::transport::datachannel::Restriction restriction;
        const viscore::datachannel::FormatFields fields{ .type = "Decimal", .restriction = restriction };

        const auto result{ viscore::datachannel::buildFormat(fields) };

        REQUIRE(result.format.has_value());
        CHECK(result.format->restriction().has_value());
    }
}
