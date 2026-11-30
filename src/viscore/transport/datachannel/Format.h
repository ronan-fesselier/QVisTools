#pragma once

#include <dnv/vista/sdk/core/ParsingErrors.h>
#include <dnv/vista/sdk/transport/datachannel/DataChannel.h>

#include <optional>
#include <string>
#include <string_view>

namespace viscore::datachannel
{
    namespace FormatBuildErrorType
    {
        inline constexpr std::string_view INVALID_TYPE = "INVALID_TYPE";
        inline constexpr std::string_view VALIDATION_ERROR = "VALIDATION_ERROR";
    } // namespace FormatBuildErrorType

    struct FormatFields
    {
        std::string type;
        std::optional<dnv::vista::sdk::transport::datachannel::Restriction> restriction;
    };

    struct FormatBuildResult
    {
        std::optional<dnv::vista::sdk::transport::datachannel::Format> format;
        dnv::vista::sdk::ParsingErrors errors;
    };

    [[nodiscard]] FormatBuildResult buildFormat(const FormatFields& fields);
} // namespace viscore::datachannel
