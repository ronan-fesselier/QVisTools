#pragma once

#include "viscore/transport/serialization/CustomFields.h"

#include <dnv/vista/sdk/core/ParsingErrors.h>
#include <dnv/vista/sdk/transport/datachannel/DataChannel.h>

#include <optional>
#include <string>
#include <string_view>

namespace viscore::datachannel
{
    namespace PropertyBuildErrorType
    {
        inline constexpr std::string_view MISSING_RANGE_FOR_DECIMAL = "MISSING_RANGE_FOR_DECIMAL";
        inline constexpr std::string_view MISSING_UNIT_FOR_DECIMAL = "MISSING_UNIT_FOR_DECIMAL";
        inline constexpr std::string_view MISSING_ALERT_PRIORITY_FOR_ALERT = "MISSING_ALERT_PRIORITY_FOR_ALERT";
        inline constexpr std::string_view REQUIRED_FIELD_MISSING = "REQUIRED_FIELD_MISSING";
    } // namespace PropertyBuildErrorType

    struct PropertyFields
    {
        dnv::vista::sdk::transport::datachannel::DataChannelType dataChannelType;
        dnv::vista::sdk::transport::datachannel::Format format;
        std::optional<dnv::vista::sdk::transport::datachannel::Range> range;
        std::optional<dnv::vista::sdk::transport::datachannel::Unit> unit;
        std::optional<std::string> qualityCoding;
        std::optional<std::string> alertPriority;
        std::optional<std::string> name;
        std::optional<std::string> remarks;
        viscore::transport::CustomFields customProperties;
    };

    struct PropertyBuildResult
    {
        std::optional<dnv::vista::sdk::transport::datachannel::Property> property;
        dnv::vista::sdk::ParsingErrors errors;
    };

    [[nodiscard]] PropertyBuildResult buildProperty(const PropertyFields& fields);
} // namespace viscore::datachannel
