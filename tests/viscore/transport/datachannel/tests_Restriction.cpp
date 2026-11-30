#include <viscore/transport/datachannel/Restriction.h>

#include <doctest/doctest.h>

#include <limits>

TEST_SUITE("Restriction")
{
    TEST_CASE("buildRestriction builds a valid Restriction with no fields set")
    {
        const viscore::datachannel::RestrictionFields fields{};

        const auto result{ viscore::datachannel::buildRestriction(fields) };

        REQUIRE(result.restriction.has_value());
        CHECK_FALSE(result.errors.hasErrors());
        CHECK_FALSE(result.restriction->enumeration().has_value());
    }

    TEST_CASE("buildRestriction includes provided fields")
    {
        viscore::datachannel::RestrictionFields fields{};
        fields.fractionDigits = 2;
        fields.totalDigits = 8;
        fields.maxInclusive = 200.0;
        fields.minInclusive = -150.0;
        fields.pattern = "[0-9]+";
        fields.whiteSpace = "Collapse";

        const auto result{ viscore::datachannel::buildRestriction(fields) };

        REQUIRE(result.restriction.has_value());
        CHECK_FALSE(result.errors.hasErrors());
        CHECK(*result.restriction->fractionDigits() == 2);
        CHECK(*result.restriction->totalDigits() == 8);
        CHECK(*result.restriction->maxInclusive() == 200.0);
        CHECK(*result.restriction->minInclusive() == -150.0);
        REQUIRE(result.restriction->pattern().has_value());
        CHECK(*result.restriction->pattern() == "[0-9]+");
        CHECK(
            *result.restriction->whiteSpace() ==
            dnv::vista::sdk::transport::datachannel::Restriction::WhiteSpace::Collapse);
    }

    TEST_CASE("buildRestriction treats an empty pattern as absent")
    {
        viscore::datachannel::RestrictionFields fields{};
        fields.pattern = "";

        const auto result{ viscore::datachannel::buildRestriction(fields) };

        REQUIRE(result.restriction.has_value());
        CHECK_FALSE(result.restriction->pattern().has_value());
    }

    TEST_CASE("buildRestriction reports an error for a zero total digits")
    {
        viscore::datachannel::RestrictionFields fields{};
        fields.totalDigits = 0;

        const auto result{ viscore::datachannel::buildRestriction(fields) };

        CHECK_FALSE(result.restriction.has_value());
        REQUIRE(result.errors.hasErrors());
        CHECK(result.errors.hasErrorType(viscore::datachannel::RestrictionBuildErrorType::INVALID_TOTAL_DIGITS));
    }

    TEST_CASE("buildRestriction reports an error for an invalid pattern")
    {
        viscore::datachannel::RestrictionFields fields{};
        fields.pattern = "[0-9";

        const auto result{ viscore::datachannel::buildRestriction(fields) };

        CHECK_FALSE(result.restriction.has_value());
        REQUIRE(result.errors.hasErrors());
        CHECK(result.errors.hasErrorType(viscore::datachannel::RestrictionBuildErrorType::INVALID_PATTERN));
    }

    TEST_CASE("buildRestriction reports an error for an invalid whiteSpace value")
    {
        viscore::datachannel::RestrictionFields fields{};
        fields.whiteSpace = "NotAValidValue";

        const auto result{ viscore::datachannel::buildRestriction(fields) };

        CHECK_FALSE(result.restriction.has_value());
        REQUIRE(result.errors.hasErrors());
        CHECK(result.errors.hasErrorType(viscore::datachannel::RestrictionBuildErrorType::INVALID_WHITE_SPACE));
    }

    TEST_CASE("buildRestriction reports an error when minInclusive is greater than maxInclusive")
    {
        viscore::datachannel::RestrictionFields fields{};
        fields.minInclusive = 10.0;
        fields.maxInclusive = 5.0;

        const auto result{ viscore::datachannel::buildRestriction(fields) };

        CHECK_FALSE(result.restriction.has_value());
        REQUIRE(result.errors.hasErrors());
        CHECK(result.errors.hasErrorType(viscore::datachannel::RestrictionBuildErrorType::INVALID_BOUND_ORDER));
    }

    TEST_CASE("buildRestriction reports an error when minExclusive is greater than or equal to maxExclusive")
    {
        viscore::datachannel::RestrictionFields fields{};
        fields.minExclusive = 5.0;
        fields.maxExclusive = 5.0;

        const auto result{ viscore::datachannel::buildRestriction(fields) };

        CHECK_FALSE(result.restriction.has_value());
        REQUIRE(result.errors.hasErrors());
        CHECK(result.errors.hasErrorType(viscore::datachannel::RestrictionBuildErrorType::INVALID_BOUND_ORDER));
    }

    TEST_CASE("buildRestriction reports an error when minLength is greater than maxLength")
    {
        viscore::datachannel::RestrictionFields fields{};
        fields.minLength = 10;
        fields.maxLength = 5;

        const auto result{ viscore::datachannel::buildRestriction(fields) };

        CHECK_FALSE(result.restriction.has_value());
        REQUIRE(result.errors.hasErrors());
        CHECK(result.errors.hasErrorType(viscore::datachannel::RestrictionBuildErrorType::INVALID_LENGTH_ORDER));
    }

    TEST_CASE("buildRestriction rejects non-finite numeric bounds")
    {
        viscore::datachannel::RestrictionFields fields{};
        fields.maxInclusive = std::numeric_limits<double>::quiet_NaN();

        const auto result{ viscore::datachannel::buildRestriction(fields) };

        CHECK_FALSE(result.restriction.has_value());
        REQUIRE(result.errors.hasErrors());
        CHECK(result.errors.hasErrorType(viscore::datachannel::RestrictionBuildErrorType::INVALID_MAX_INCLUSIVE));
    }

    TEST_CASE("buildRestriction includes an enumeration when provided")
    {
        viscore::datachannel::RestrictionFields fields{};
        fields.enumeration = std::vector<std::string>{ "A", "B", "C" };

        const auto result{ viscore::datachannel::buildRestriction(fields) };

        REQUIRE(result.restriction.has_value());
        REQUIRE(result.restriction->enumeration().has_value());
        CHECK(result.restriction->enumeration()->size() == 3);
    }
}
