#include <viscore/transport/datachannel/Header.h>

#include <doctest/doctest.h>

TEST_SUITE("Header")
{
    TEST_CASE("buildHeader builds a valid Header from the minimal required fields")
    {
        const viscore::datachannel::HeaderFields fields{ .shipId = "IMO1234567",
                                                         .configurationId = "export-IMO1234567",
                                                         .configurationVersion = std::nullopt,
                                                         .configurationTimeStamp = "2026-11-27T21:43:33+00:00",
                                                         .versionInformation = std::nullopt,
                                                         .author = std::nullopt,
                                                         .dateCreated = std::nullopt,
                                                         .customHeaders = std::nullopt };

        const auto result{ viscore::datachannel::buildHeader(fields) };

        REQUIRE(result.header.has_value());
        CHECK_FALSE(result.errors.hasErrors());
        CHECK(result.header->shipId().isImoNumber());
        CHECK(result.header->dataChannelListId().id() == "export-IMO1234567");
    }

    TEST_CASE("buildHeader builds a valid Header from a non-IMO ship ID")
    {
        const viscore::datachannel::HeaderFields fields{ .shipId = "some-vessel-identifier",
                                                         .configurationId = "export-some-vessel-identifier",
                                                         .configurationVersion = std::nullopt,
                                                         .configurationTimeStamp = "2026-11-27T21:43:33+00:00",
                                                         .versionInformation = std::nullopt,
                                                         .author = std::nullopt,
                                                         .dateCreated = std::nullopt,
                                                         .customHeaders = std::nullopt };

        const auto result{ viscore::datachannel::buildHeader(fields) };

        REQUIRE(result.header.has_value());
        CHECK_FALSE(result.header->shipId().isImoNumber());
    }

    TEST_CASE("buildHeader includes optional version information when provided")
    {
        const viscore::datachannel::HeaderFields fields{
            .shipId = "IMO1234567",
            .configurationId = "export-IMO1234567",
            .configurationVersion = "1",
            .configurationTimeStamp = "2026-11-27T21:43:33+00:00",
            .versionInformation =
                viscore::datachannel::HeaderVersionInformation{
                    .namingRule = "dnv", .namingSchemeVersion = "v2", .referenceUrl = "https://docs.vista.dnv.com" },
            .author = "DNV",
            .dateCreated = std::nullopt,
            .customHeaders = std::nullopt
        };

        const auto result{ viscore::datachannel::buildHeader(fields) };

        REQUIRE(result.header.has_value());
        CHECK(result.header->dataChannelListId().version().has_value());
        CHECK(*result.header->dataChannelListId().version() == "1");
        REQUIRE(result.header->versionInformation().has_value());
        CHECK(result.header->versionInformation()->namingRule() == "dnv");
        REQUIRE(result.header->author().has_value());
        CHECK(*result.header->author() == "DNV");
    }

    TEST_CASE("buildHeader reports an error for an empty ship ID")
    {
        const viscore::datachannel::HeaderFields fields{ .shipId = "",
                                                         .configurationId = "export-IMO1234567",
                                                         .configurationVersion = std::nullopt,
                                                         .configurationTimeStamp = "2026-11-27T21:43:33+00:00",
                                                         .versionInformation = std::nullopt,
                                                         .author = std::nullopt,
                                                         .dateCreated = std::nullopt,
                                                         .customHeaders = std::nullopt };

        const auto result{ viscore::datachannel::buildHeader(fields) };

        CHECK_FALSE(result.header.has_value());
        REQUIRE(result.errors.hasErrors());
        CHECK(result.errors.hasErrorType(viscore::datachannel::HeaderBuildErrorType::INVALID_SHIP_ID));
    }

    TEST_CASE("buildHeader reports an error for an invalid timestamp")
    {
        const viscore::datachannel::HeaderFields fields{ .shipId = "IMO1234567",
                                                         .configurationId = "export-IMO1234567",
                                                         .configurationVersion = std::nullopt,
                                                         .configurationTimeStamp = "not-a-timestamp",
                                                         .versionInformation = std::nullopt,
                                                         .author = std::nullopt,
                                                         .dateCreated = std::nullopt,
                                                         .customHeaders = std::nullopt };

        const auto result{ viscore::datachannel::buildHeader(fields) };

        CHECK_FALSE(result.header.has_value());
        REQUIRE(result.errors.hasErrors());
        CHECK(result.errors.hasErrorType(viscore::datachannel::HeaderBuildErrorType::INVALID_TIME_STAMP));
    }

    TEST_CASE("buildHeader includes a valid date created")
    {
        const viscore::datachannel::HeaderFields fields{ .shipId = "IMO1234567",
                                                         .configurationId = "export-IMO1234567",
                                                         .configurationVersion = std::nullopt,
                                                         .configurationTimeStamp = "2026-11-28T08:54:33+00:00",
                                                         .versionInformation = std::nullopt,
                                                         .author = std::nullopt,
                                                         .dateCreated = "2026-11-28T08:54:33+00:00",
                                                         .customHeaders = std::nullopt };

        const auto result{ viscore::datachannel::buildHeader(fields) };

        REQUIRE(result.header.has_value());
        CHECK_FALSE(result.errors.hasErrors());
        REQUIRE(result.header->dateCreated().has_value());
        CHECK(result.header->dateCreated()->toString() == "2026-11-28T08:54:33Z");
    }

    TEST_CASE("buildHeader reports an error for an invalid date created")
    {
        const viscore::datachannel::HeaderFields fields{ .shipId = "IMO1234567",
                                                         .configurationId = "export-IMO1234567",
                                                         .configurationVersion = std::nullopt,
                                                         .configurationTimeStamp = "2026-11-28T08:54:33+00:00",
                                                         .versionInformation = std::nullopt,
                                                         .author = std::nullopt,
                                                         .dateCreated = "not-a-date",
                                                         .customHeaders = std::nullopt };

        const auto result{ viscore::datachannel::buildHeader(fields) };

        CHECK_FALSE(result.header.has_value());
        REQUIRE(result.errors.hasErrors());
        CHECK(result.errors.hasErrorType(viscore::datachannel::HeaderBuildErrorType::INVALID_DATE_CREATED));
    }

    TEST_CASE("buildHeader treats an empty date created as absent")
    {
        const viscore::datachannel::HeaderFields fields{ .shipId = "IMO1234567",
                                                         .configurationId = "export-IMO1234567",
                                                         .configurationVersion = std::nullopt,
                                                         .configurationTimeStamp = "2026-11-28T08:54:33+00:00",
                                                         .versionInformation = std::nullopt,
                                                         .author = std::nullopt,
                                                         .dateCreated = "",
                                                         .customHeaders = std::nullopt };

        const auto result{ viscore::datachannel::buildHeader(fields) };

        REQUIRE(result.header.has_value());
        CHECK_FALSE(result.errors.hasErrors());
        CHECK_FALSE(result.header->dateCreated().has_value());
    }

    TEST_CASE("buildHeader treats an empty configurationVersion as absent")
    {
        const viscore::datachannel::HeaderFields fields{ .shipId = "IMO1234567",
                                                         .configurationId = "export-IMO1234567",
                                                         .configurationVersion = "",
                                                         .configurationTimeStamp = "2026-11-28T08:54:33+00:00",
                                                         .versionInformation = std::nullopt,
                                                         .author = std::nullopt,
                                                         .dateCreated = std::nullopt,
                                                         .customHeaders = std::nullopt };

        const auto result{ viscore::datachannel::buildHeader(fields) };

        REQUIRE(result.header.has_value());
        CHECK_FALSE(result.header->dataChannelListId().version().has_value());
    }

    TEST_CASE("buildHeader reports an error for an empty configuration ID")
    {
        const viscore::datachannel::HeaderFields fields{ .shipId = "IMO1234567",
                                                         .configurationId = "",
                                                         .configurationVersion = std::nullopt,
                                                         .configurationTimeStamp = "2026-11-28T08:54:33+00:00",
                                                         .versionInformation = std::nullopt,
                                                         .author = std::nullopt,
                                                         .dateCreated = std::nullopt,
                                                         .customHeaders = std::nullopt };

        const auto result{ viscore::datachannel::buildHeader(fields) };

        CHECK_FALSE(result.header.has_value());
        REQUIRE(result.errors.hasErrors());
        CHECK(result.errors.hasErrorType(viscore::datachannel::HeaderBuildErrorType::INVALID_CONFIGURATION_ID));
    }

    TEST_CASE("buildHeader reports an error for a whitespace-only configuration ID")
    {
        const viscore::datachannel::HeaderFields fields{ .shipId = "IMO1234567",
                                                         .configurationId = "   ",
                                                         .configurationVersion = std::nullopt,
                                                         .configurationTimeStamp = "2026-11-28T08:54:33+00:00",
                                                         .versionInformation = std::nullopt,
                                                         .author = std::nullopt,
                                                         .dateCreated = std::nullopt,
                                                         .customHeaders = std::nullopt };

        const auto result{ viscore::datachannel::buildHeader(fields) };

        CHECK_FALSE(result.header.has_value());
        REQUIRE(result.errors.hasErrors());
        CHECK(result.errors.hasErrorType(viscore::datachannel::HeaderBuildErrorType::INVALID_CONFIGURATION_ID));
    }

    TEST_CASE("buildHeader treats whitespace-only optional fields as absent")
    {
        const viscore::datachannel::HeaderFields fields{ .shipId = "IMO1234567",
                                                         .configurationId = "export-IMO1234567",
                                                         .configurationVersion = "   ",
                                                         .configurationTimeStamp = "2026-11-29T08:54:33+00:00",
                                                         .versionInformation = std::nullopt,
                                                         .author = "   ",
                                                         .dateCreated = "   ",
                                                         .customHeaders = std::nullopt };

        const auto result{ viscore::datachannel::buildHeader(fields) };

        REQUIRE(result.header.has_value());
        CHECK_FALSE(result.errors.hasErrors());
        CHECK_FALSE(result.header->dataChannelListId().version().has_value());
        CHECK_FALSE(result.header->author().has_value());
        CHECK_FALSE(result.header->dateCreated().has_value());
    }

    TEST_CASE("buildHeader treats an empty version information reference URL as absent")
    {
        const viscore::datachannel::HeaderFields fields{
            .shipId = "IMO1234567",
            .configurationId = "export-IMO1234567",
            .configurationVersion = std::nullopt,
            .configurationTimeStamp = "2026-11-28T08:54:33+00:00",
            .versionInformation = viscore::datachannel::HeaderVersionInformation{ .namingRule = "dnv",
                                                                                  .namingSchemeVersion = "v2",
                                                                                  .referenceUrl = "" },
            .author = std::nullopt,
            .dateCreated = std::nullopt,
            .customHeaders = std::nullopt
        };

        const auto result{ viscore::datachannel::buildHeader(fields) };

        REQUIRE(result.header.has_value());
        REQUIRE(result.header->versionInformation().has_value());
        CHECK_FALSE(result.header->versionInformation()->referenceUrl().has_value());
    }

    TEST_CASE("buildHeader treats an empty author as absent")
    {
        const viscore::datachannel::HeaderFields fields{ .shipId = "IMO1234567",
                                                         .configurationId = "export-IMO1234567",
                                                         .configurationVersion = std::nullopt,
                                                         .configurationTimeStamp = "2026-11-28T08:54:33+00:00",
                                                         .versionInformation = std::nullopt,
                                                         .author = "",
                                                         .dateCreated = std::nullopt,
                                                         .customHeaders = std::nullopt };

        const auto result{ viscore::datachannel::buildHeader(fields) };

        REQUIRE(result.header.has_value());
        CHECK_FALSE(result.header->author().has_value());
    }

    TEST_CASE("buildHeader accumulates errors from multiple invalid fields instead of stopping at the first one")
    {
        const viscore::datachannel::HeaderFields fields{ .shipId = "",
                                                         .configurationId = "export-IMO1234567",
                                                         .configurationVersion = std::nullopt,
                                                         .configurationTimeStamp = "not-a-timestamp",
                                                         .versionInformation = std::nullopt,
                                                         .author = std::nullopt,
                                                         .dateCreated = "also-not-a-date",
                                                         .customHeaders = std::nullopt };

        const auto result{ viscore::datachannel::buildHeader(fields) };

        CHECK_FALSE(result.header.has_value());
        CHECK(result.errors.count() == 3);
    }

    TEST_CASE("buildHeader includes custom headers when provided")
    {
        auto customHeaders{ dnv::vista::sdk::transport::serialization::json::SerializableDocument::object() };
        customHeaders.set(
            "vendorField",
            dnv::vista::sdk::transport::serialization::json::SerializableDocument{ std::string{ "vendorValue" } });

        const viscore::datachannel::HeaderFields fields{ .shipId = "IMO1234567",
                                                         .configurationId = "export-IMO1234567",
                                                         .configurationVersion = std::nullopt,
                                                         .configurationTimeStamp = "2026-11-29T13:35:33+00:00",
                                                         .versionInformation = std::nullopt,
                                                         .author = std::nullopt,
                                                         .dateCreated = std::nullopt,
                                                         .customHeaders = customHeaders };

        const auto result{ viscore::datachannel::buildHeader(fields) };

        REQUIRE(result.header.has_value());
        REQUIRE(result.header->customHeaders().has_value());
        CHECK(result.header->customHeaders()->find("vendorField")->asString() == "vendorValue");
    }
}
