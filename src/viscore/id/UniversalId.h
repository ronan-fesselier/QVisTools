#pragma once

#include <dnv/vista/sdk/core/LocalIdBuilder.h>
#include <dnv/vista/sdk/core/ParsingErrors.h>
#include <dnv/vista/sdk/core/VisVersions.h>

#include <optional>
#include <string>
#include <string_view>

namespace viscore::id
{
    namespace UniversalIdBuildErrorType
    {
        inline constexpr std::string_view INVALID_IMO_NUMBER = "INVALID_IMO_NUMBER";
        inline constexpr std::string_view VALIDATION_ERROR = "VALIDATION_ERROR";
    } // namespace UniversalIdBuildErrorType

    struct UniversalIdBuildResult
    {
        std::optional<std::string> universalId;
        dnv::vista::sdk::ParsingErrors errors;
    };

    [[nodiscard]] UniversalIdBuildResult buildUniversalId(
        dnv::vista::sdk::VisVersion version,
        const std::string& imoNumberText,
        const dnv::vista::sdk::LocalIdBuilder& localIdBuilder);
} // namespace viscore::id
