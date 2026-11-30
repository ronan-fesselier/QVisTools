#pragma once

#include <dnv/vista/sdk/core/ParsingErrors.h>
#include <dnv/vista/sdk/transport/datachannel/DataChannel.h>

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace viscore::datachannel
{
    namespace RestrictionBuildErrorType
    {
        inline constexpr std::string_view INVALID_MAX_EXCLUSIVE = "INVALID_MAX_EXCLUSIVE";
        inline constexpr std::string_view INVALID_MAX_INCLUSIVE = "INVALID_MAX_INCLUSIVE";
        inline constexpr std::string_view INVALID_MIN_EXCLUSIVE = "INVALID_MIN_EXCLUSIVE";
        inline constexpr std::string_view INVALID_MIN_INCLUSIVE = "INVALID_MIN_INCLUSIVE";
        inline constexpr std::string_view INVALID_BOUND_ORDER = "INVALID_BOUND_ORDER";
        inline constexpr std::string_view INVALID_LENGTH_ORDER = "INVALID_LENGTH_ORDER";
        inline constexpr std::string_view INVALID_WHITE_SPACE = "INVALID_WHITE_SPACE";
        inline constexpr std::string_view INVALID_TOTAL_DIGITS = "INVALID_TOTAL_DIGITS";
        inline constexpr std::string_view INVALID_PATTERN = "INVALID_PATTERN";
        inline constexpr std::string_view VALIDATION_ERROR = "VALIDATION_ERROR";
    } // namespace RestrictionBuildErrorType

    struct RestrictionFields
    {
        std::optional<std::vector<std::string>> enumeration;
        std::optional<std::uint32_t> fractionDigits;
        std::optional<std::uint32_t> length;
        std::optional<double> maxExclusive;
        std::optional<double> maxInclusive;
        std::optional<std::uint32_t> maxLength;
        std::optional<double> minExclusive;
        std::optional<double> minInclusive;
        std::optional<std::uint32_t> minLength;
        std::optional<std::string> pattern;
        std::optional<std::uint32_t> totalDigits;
        std::optional<std::string> whiteSpace;
    };

    struct RestrictionBuildResult
    {
        std::optional<dnv::vista::sdk::transport::datachannel::Restriction> restriction;
        dnv::vista::sdk::ParsingErrors errors;
    };

    [[nodiscard]] RestrictionBuildResult buildRestriction(const RestrictionFields& fields);
} // namespace viscore::datachannel
