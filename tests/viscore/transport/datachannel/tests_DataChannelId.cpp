#include <viscore/transport/datachannel/DataChannelId.h>

#include <doctest/doctest.h>

TEST_SUITE("DataChannelId")
{
    TEST_CASE("buildDataChannelId builds a valid DataChannelId from the minimal required fields")
    {
        const viscore::datachannel::DataChannelIdFields fields{
            .localId = "/dnv-v2/vis-3-11a/411.1/C101.31-2/meta/qty-temperature",
            .shortId = std::nullopt,
            .nameObject = std::nullopt
        };

        const auto result{ viscore::datachannel::buildDataChannelId(fields) };

        REQUIRE(result.dataChannelId.has_value());
        CHECK_FALSE(result.errors.hasErrors());
        CHECK_FALSE(result.dataChannelId->shortId().has_value());
        CHECK_FALSE(result.dataChannelId->nameObject().has_value());
    }

    TEST_CASE("buildDataChannelId reports an error for an invalid Local ID")
    {
        const viscore::datachannel::DataChannelIdFields fields{ .localId = "not-a-local-id",
                                                                .shortId = std::nullopt,
                                                                .nameObject = std::nullopt };

        const auto result{ viscore::datachannel::buildDataChannelId(fields) };

        CHECK_FALSE(result.dataChannelId.has_value());
        REQUIRE(result.errors.hasErrors());
        CHECK(result.errors.hasErrorType(viscore::datachannel::DataChannelIdBuildErrorType::INVALID_LOCAL_ID));
    }

    TEST_CASE("buildDataChannelId includes an optional short ID when provided")
    {
        const viscore::datachannel::DataChannelIdFields fields{
            .localId = "/dnv-v2/vis-3-11a/411.1/C101.31-2/meta/qty-temperature",
            .shortId = "0010",
            .nameObject = std::nullopt
        };

        const auto result{ viscore::datachannel::buildDataChannelId(fields) };

        REQUIRE(result.dataChannelId.has_value());
        REQUIRE(result.dataChannelId->shortId().has_value());
        CHECK(*result.dataChannelId->shortId() == "0010");
    }

    TEST_CASE("buildDataChannelId treats an empty short ID as absent")
    {
        const viscore::datachannel::DataChannelIdFields fields{
            .localId = "/dnv-v2/vis-3-11a/411.1/C101.31-2/meta/qty-temperature",
            .shortId = "",
            .nameObject = std::nullopt
        };

        const auto result{ viscore::datachannel::buildDataChannelId(fields) };

        REQUIRE(result.dataChannelId.has_value());
        CHECK_FALSE(result.dataChannelId->shortId().has_value());
    }

    TEST_CASE("buildDataChannelId includes an optional name object when provided")
    {
        const viscore::datachannel::DataChannelIdFields fields{
            .localId = "/dnv-v2/vis-3-11a/411.1/C101.31-2/meta/qty-temperature",
            .shortId = std::nullopt,
            .nameObject =
                viscore::datachannel::NameObjectFields{ .namingRule = "dnv-v2", .customNameObjects = std::nullopt }
        };

        const auto result{ viscore::datachannel::buildDataChannelId(fields) };

        REQUIRE(result.dataChannelId.has_value());
        REQUIRE(result.dataChannelId->nameObject().has_value());
        CHECK(result.dataChannelId->nameObject()->namingRule() == "dnv-v2");
    }

    TEST_CASE("buildDataChannelId reports an error for an empty naming rule")
    {
        const viscore::datachannel::DataChannelIdFields fields{
            .localId = "/dnv-v2/vis-3-11a/411.1/C101.31-2/meta/qty-temperature",
            .shortId = std::nullopt,
            .nameObject =
                viscore::datachannel::NameObjectFields{ .namingRule = "   ", .customNameObjects = std::nullopt }
        };

        const auto result{ viscore::datachannel::buildDataChannelId(fields) };

        CHECK_FALSE(result.dataChannelId.has_value());
        REQUIRE(result.errors.hasErrors());
        CHECK(result.errors.hasErrorType(viscore::datachannel::DataChannelIdBuildErrorType::INVALID_NAMING_RULE));
    }

    TEST_CASE("buildDataChannelId includes custom name objects when provided")
    {
        auto customNameObjects{ dnv::vista::sdk::transport::serialization::json::SerializableDocument::object() };
        customNameObjects.set(
            "vendorField",
            dnv::vista::sdk::transport::serialization::json::SerializableDocument{ std::string{ "vendorValue" } });

        const viscore::datachannel::DataChannelIdFields fields{
            .localId = "/dnv-v2/vis-3-11a/411.1/C101.31-2/meta/qty-temperature",
            .shortId = std::nullopt,
            .nameObject =
                viscore::datachannel::NameObjectFields{ .namingRule = "dnv-v2", .customNameObjects = customNameObjects }
        };

        const auto result{ viscore::datachannel::buildDataChannelId(fields) };

        REQUIRE(result.dataChannelId.has_value());
        REQUIRE(result.dataChannelId->nameObject().has_value());
        REQUIRE(result.dataChannelId->nameObject()->customNameObjects().has_value());
        CHECK(
            result.dataChannelId->nameObject()->customNameObjects()->find("vendorField")->asString() == "vendorValue");
    }
}
