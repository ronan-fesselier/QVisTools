#pragma once

#include "viscore/transport/serialization/CustomFields.h"

#include <dnv/vista/sdk/core/ParsingErrors.h>
#include <dnv/vista/sdk/transport/datachannel/DataChannel.h>

#include <optional>
#include <string>
#include <string_view>

namespace viscore::datachannel
{
    namespace DataChannelIdBuildErrorType
    {
        inline constexpr std::string_view INVALID_LOCAL_ID = "INVALID_LOCAL_ID";
        inline constexpr std::string_view INVALID_NAMING_RULE = "INVALID_NAMING_RULE";
        inline constexpr std::string_view VALIDATION_ERROR = "VALIDATION_ERROR";
    } // namespace DataChannelIdBuildErrorType

    struct NameObjectFields
    {
        std::string namingRule;
        viscore::transport::CustomFields customNameObjects;
    };

    struct DataChannelIdFields
    {
        std::string localId;
        std::optional<std::string> shortId;
        std::optional<NameObjectFields> nameObject;
    };

    struct DataChannelIdBuildResult
    {
        std::optional<dnv::vista::sdk::transport::datachannel::DataChannelId> dataChannelId;
        dnv::vista::sdk::ParsingErrors errors;
    };

    [[nodiscard]] DataChannelIdBuildResult buildDataChannelId(const DataChannelIdFields& fields);
} // namespace viscore::datachannel
