#pragma once

#include "viscore/transport/serialization/CustomFields.h"

#include <dnv/vista/sdk/core/ParsingErrors.h>
#include <dnv/vista/sdk/transport/datachannel/DataChannel.h>
#include <dnv/vista/sdk/transport/ShipId.h>
#include <dnv/vista/sdk/types/datetime/DateTimeOffset.h>

#include <optional>
#include <string>
#include <string_view>

namespace viscore::datachannel
{
    namespace HeaderBuildErrorType
    {
        inline constexpr std::string_view INVALID_SHIP_ID = "INVALID_SHIP_ID";
        inline constexpr std::string_view INVALID_CONFIGURATION_ID = "INVALID_CONFIGURATION_ID";
        inline constexpr std::string_view INVALID_TIME_STAMP = "INVALID_TIME_STAMP";
        inline constexpr std::string_view INVALID_DATE_CREATED = "INVALID_DATE_CREATED";
        inline constexpr std::string_view VALIDATION_ERROR = "VALIDATION_ERROR";
    } // namespace HeaderBuildErrorType

    struct HeaderVersionInformation
    {
        std::string namingRule;
        std::string namingSchemeVersion;
        std::optional<std::string> referenceUrl;
    };

    struct HeaderFields
    {
        std::string shipId;
        std::string configurationId;
        std::optional<std::string> configurationVersion;
        std::string configurationTimeStamp;
        std::optional<HeaderVersionInformation> versionInformation;
        std::optional<std::string> author;
        std::optional<std::string> dateCreated;
        viscore::transport::CustomFields customHeaders;
    };

    struct HeaderBuildResult
    {
        std::optional<dnv::vista::sdk::transport::datachannel::Header> header;
        dnv::vista::sdk::ParsingErrors errors;
    };

    [[nodiscard]] HeaderBuildResult buildHeader(const HeaderFields& fields);
} // namespace viscore::datachannel
