#pragma once

#include <dnv/vista/sdk/core/ParsingErrors.h>
#include <dnv/vista/sdk/transport/datachannel/DataChannel.h>

#include <optional>
#include <string_view>

namespace viscore::datachannel
{
    namespace RangeBuildErrorType
    {
        inline constexpr std::string_view INVALID_BOUND = "INVALID_BOUND";
        inline constexpr std::string_view LOW_GREATER_THAN_HIGH = "LOW_GREATER_THAN_HIGH";
        inline constexpr std::string_view VALIDATION_ERROR = "VALIDATION_ERROR";
    } // namespace RangeBuildErrorType

    struct RangeFields
    {
        double low;
        double high;
    };

    struct RangeBuildResult
    {
        std::optional<dnv::vista::sdk::transport::datachannel::Range> range;
        dnv::vista::sdk::ParsingErrors errors;
    };

    [[nodiscard]] RangeBuildResult buildRange(const RangeFields& fields);
} // namespace viscore::datachannel
