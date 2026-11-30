#include <viscore/transport/datachannel/DataChannelListPackage.h>

#include <viscore/transport/datachannel/DataChannel.h>
#include <viscore/transport/datachannel/DataChannelId.h>
#include <viscore/transport/datachannel/Header.h>
#include <viscore/transport/datachannel/Property.h>

#include <doctest/doctest.h>

namespace
{
    dnv::vista::sdk::transport::datachannel::Header makeHeader()
    {
        const auto result{ viscore::datachannel::buildHeader({ .shipId = "IMO1234567",
                                                               .configurationId = "export-IMO1234567",
                                                               .configurationVersion = std::nullopt,
                                                               .configurationTimeStamp = "2026-11-28T08:54:33+00:00",
                                                               .versionInformation = std::nullopt,
                                                               .author = std::nullopt,
                                                               .dateCreated = std::nullopt,
                                                               .customHeaders = std::nullopt }) };
        return *result.header;
    }

    dnv::vista::sdk::transport::datachannel::DataChannel makeDataChannel(const std::string& localId)
    {
        const auto dataChannelIdResult{ viscore::datachannel::buildDataChannelId(
            { .localId = localId, .shortId = std::nullopt, .nameObject = std::nullopt }) };

        const auto propertyResult{ viscore::datachannel::buildProperty(
            { .dataChannelType = dnv::vista::sdk::transport::datachannel::DataChannelType{ "Inst" },
              .format = dnv::vista::sdk::transport::datachannel::Format{ "String" },
              .range = std::nullopt,
              .unit = std::nullopt,
              .qualityCoding = std::nullopt,
              .alertPriority = std::nullopt,
              .name = std::nullopt,
              .remarks = std::nullopt,
              .customProperties = std::nullopt }) };

        const auto result{ viscore::datachannel::buildDataChannel(
            { .dataChannelId = *dataChannelIdResult.dataChannelId, .property = *propertyResult.property }) };
        return *result.dataChannel;
    }
} // namespace

TEST_SUITE("DataChannelListPackage")
{
    TEST_CASE("buildDataChannelListPackage builds a valid package with one data channel")
    {
        const viscore::datachannel::DataChannelListPackageFields fields{
            .header = makeHeader(),
            .dataChannels = { makeDataChannel("/dnv-v2/vis-3-11a/411.1/C101.31-2/meta/qty-temperature") }
        };

        const auto result{ viscore::datachannel::buildDataChannelListPackage(fields) };

        REQUIRE(result.package.has_value());
        CHECK_FALSE(result.errors.hasErrors());
        CHECK(result.package->dataChannelList().size() == 1);
    }

    TEST_CASE("buildDataChannelListPackage builds a valid package with no data channels")
    {
        const viscore::datachannel::DataChannelListPackageFields fields{ .header = makeHeader(), .dataChannels = {} };

        const auto result{ viscore::datachannel::buildDataChannelListPackage(fields) };

        REQUIRE(result.package.has_value());
        CHECK_FALSE(result.errors.hasErrors());
        CHECK(result.package->dataChannelList().size() == 0);
    }

    TEST_CASE("buildDataChannelListPackage reports an error for duplicate LocalIds")
    {
        const viscore::datachannel::DataChannelListPackageFields fields{
            .header = makeHeader(),
            .dataChannels = { makeDataChannel("/dnv-v2/vis-3-11a/411.1/C101.31-2/meta/qty-temperature"),
                              makeDataChannel("/dnv-v2/vis-3-11a/411.1/C101.31-2/meta/qty-temperature") }
        };

        const auto result{ viscore::datachannel::buildDataChannelListPackage(fields) };

        CHECK_FALSE(result.package.has_value());
        REQUIRE(result.errors.hasErrors());
        CHECK(result.errors.hasErrorType(
            viscore::datachannel::DataChannelListPackageBuildErrorType::DUPLICATE_DATA_CHANNEL));
    }
}
