#include <viscore/transport/datachannel/DataChannel.h>

#include <viscore/transport/datachannel/DataChannelId.h>
#include <viscore/transport/datachannel/Property.h>

#include <doctest/doctest.h>

TEST_SUITE("DataChannel")
{
    TEST_CASE("buildDataChannel builds a valid DataChannel from a DataChannelId and a Property")
    {
        const auto dataChannelIdResult{ viscore::datachannel::buildDataChannelId(
            { .localId = "/dnv-v2/vis-3-11a/411.1/C101.31-2/meta/qty-temperature",
              .shortId = std::nullopt,
              .nameObject = std::nullopt }) };
        REQUIRE(dataChannelIdResult.dataChannelId.has_value());

        const viscore::datachannel::PropertyFields propertyFields{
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
        const auto propertyResult{ viscore::datachannel::buildProperty(propertyFields) };
        REQUIRE(propertyResult.property.has_value());

        const viscore::datachannel::DataChannelFields fields{ .dataChannelId = *dataChannelIdResult.dataChannelId,
                                                              .property = *propertyResult.property };

        const auto result{ viscore::datachannel::buildDataChannel(fields) };

        REQUIRE(result.dataChannel.has_value());
        CHECK_FALSE(result.errors.hasErrors());
        CHECK(
            result.dataChannel->dataChannelId().localId().toString() ==
            "/dnv-v2/vis-3-11a/411.1/C101.31-2/meta/qty-temperature");
        CHECK(result.dataChannel->property().dataChannelType().type() == "Inst");
    }
}
