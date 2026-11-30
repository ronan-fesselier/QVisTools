#pragma once

#include <dnv/vista/sdk/core/ParsingErrors.h>
#include <dnv/vista/sdk/transport/datachannel/DataChannel.h>

#include <optional>
#include <string_view>

namespace viscore::datachannel
{
    namespace DataChannelBuildErrorType
    {
        inline constexpr std::string_view VALIDATION_ERROR = "VALIDATION_ERROR";
    } // namespace DataChannelBuildErrorType

    struct DataChannelFields
    {
        dnv::vista::sdk::transport::datachannel::DataChannelId dataChannelId;
        dnv::vista::sdk::transport::datachannel::Property property;
    };

    struct DataChannelBuildResult
    {
        std::optional<dnv::vista::sdk::transport::datachannel::DataChannel> dataChannel;
        dnv::vista::sdk::ParsingErrors errors;
    };

    [[nodiscard]] DataChannelBuildResult buildDataChannel(const DataChannelFields& fields);
} // namespace viscore::datachannel
