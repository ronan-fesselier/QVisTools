#pragma once

#include <dnv/vista/sdk/core/ParsingErrors.h>
#include <dnv/vista/sdk/transport/datachannel/DataChannel.h>

#include <optional>
#include <string_view>
#include <vector>

namespace viscore::datachannel
{
    namespace DataChannelListPackageBuildErrorType
    {
        inline constexpr std::string_view DUPLICATE_DATA_CHANNEL = "DUPLICATE_DATA_CHANNEL";
    } // namespace DataChannelListPackageBuildErrorType

    struct DataChannelListPackageFields
    {
        dnv::vista::sdk::transport::datachannel::Header header;
        std::vector<dnv::vista::sdk::transport::datachannel::DataChannel> dataChannels;
    };

    struct DataChannelListPackageBuildResult
    {
        std::optional<dnv::vista::sdk::transport::datachannel::DataChannelListPackage> package;
        dnv::vista::sdk::ParsingErrors errors;
    };

    [[nodiscard]] DataChannelListPackageBuildResult buildDataChannelListPackage(
        const DataChannelListPackageFields& fields);
} // namespace viscore::datachannel
