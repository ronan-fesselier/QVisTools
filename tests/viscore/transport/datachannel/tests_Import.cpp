#include <viscore/transport/datachannel/Import.h>

#include <SchemasRegistry.h>

#include <doctest/doctest.h>

TEST_SUITE("importDataChannelList")
{
    TEST_CASE("importDataChannelList parses the official sample Data Channel List")
    {
        const auto* blob{ dnv::vista::sdk::schemas::find("DataChannelList.sample.json") };
        REQUIRE(blob != nullptr);

        const auto result{ viscore::datachannel::importDataChannelList(blob->str()) };

        REQUIRE(result.package.has_value());
        CHECK(result.fatalErrors.empty());
        CHECK(result.skippedDataChannels.empty());
        CHECK(result.package->dataChannelList().size() == 14);
    }

    TEST_CASE("importDataChannelList reports a fatal error for invalid JSON")
    {
        const auto result{ viscore::datachannel::importDataChannelList("not json") };

        CHECK_FALSE(result.package.has_value());
        REQUIRE_FALSE(result.fatalErrors.empty());
    }

    TEST_CASE("importDataChannelList reports a fatal error when the Header is invalid")
    {
        const auto result{ viscore::datachannel::importDataChannelList(
            R"({ "Package": { "Header": { "ShipID": "" }, "DataChannelList": { "DataChannel": [] } } })") };

        CHECK_FALSE(result.package.has_value());
        REQUIRE_FALSE(result.fatalErrors.empty());
    }

    TEST_CASE("importDataChannelList skips an invalid DataChannel instead of failing the whole import")
    {
        const auto result{ viscore::datachannel::importDataChannelList(
            R"({
                "Package": {
                    "Header": {
                        "ShipID": "IMO1234567",
                        "DataChannelListID": { "ID": "export-IMO1234567", "TimeStamp": "2026-11-28T08:54:33+00:00" }
                    },
                    "DataChannelList": {
                        "DataChannel": [
                            {
                                "DataChannelID": { "LocalID": "not-a-valid-local-id" },
                                "Property": {
                                    "DataChannelType": { "Type": "Inst" },
                                    "Format": { "Type": "String" }
                                }
                            }
                        ]
                    }
                }
            })") };

        REQUIRE(result.package.has_value());
        CHECK(result.fatalErrors.empty());
        REQUIRE(result.skippedDataChannels.size() == 1);
        CHECK(result.skippedDataChannels.front().index == 0);
    }
}
