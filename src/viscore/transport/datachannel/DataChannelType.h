#pragma once

#include <dnv/vista/sdk/core/ParsingErrors.h>
#include <dnv/vista/sdk/transport/datachannel/DataChannel.h>

#include <optional>
#include <string>
#include <string_view>

namespace viscore::datachannel
{
    namespace DataChannelTypeBuildErrorType
    {
        inline constexpr std::string_view INVALID_TYPE = "INVALID_TYPE";
        inline constexpr std::string_view INVALID_UPDATE_CYCLE = "INVALID_UPDATE_CYCLE";
        inline constexpr std::string_view INVALID_CALCULATION_PERIOD = "INVALID_CALCULATION_PERIOD";
        inline constexpr std::string_view VALIDATION_ERROR = "VALIDATION_ERROR";
    } // namespace DataChannelTypeBuildErrorType

    struct DataChannelTypeFields
    {
        std::string type;
        std::optional<double> updateCycle;
        std::optional<double> calculationPeriod;
    };

    struct DataChannelTypeBuildResult
    {
        std::optional<dnv::vista::sdk::transport::datachannel::DataChannelType> dataChannelType;
        dnv::vista::sdk::ParsingErrors errors;
    };

    [[nodiscard]] DataChannelTypeBuildResult buildDataChannelType(const DataChannelTypeFields& fields);
} // namespace viscore::datachannel
