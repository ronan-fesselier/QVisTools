#pragma once

#include <dnv/vista/sdk/core/CodebookName.h>
#include <dnv/vista/sdk/core/LocalIdBuilder.h>
#include <dnv/vista/sdk/core/ParsingErrors.h>
#include <dnv/vista/sdk/core/VisVersions.h>

#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace dnv::vista::sdk
{
    class GmodPath;
    class LocalId;
} // namespace dnv::vista::sdk

namespace viscore::id
{
    namespace LocalIdBuildErrorType
    {
        inline constexpr std::string_view INVALID_TAG = "INVALID_TAG";
        inline constexpr std::string_view VALIDATION_ERROR = "VALIDATION_ERROR";
    } // namespace LocalIdBuildErrorType

    struct LocalIdBuildResult
    {
        std::optional<std::string> localId;
        dnv::vista::sdk::ParsingErrors errors;
    };

    struct LocalIdBuilderResult
    {
        std::optional<dnv::vista::sdk::LocalIdBuilder> builder;
        dnv::vista::sdk::ParsingErrors errors;
    };

    [[nodiscard]] LocalIdBuilderResult buildLocalIdBuilder(
        dnv::vista::sdk::VisVersion version,
        const std::optional<dnv::vista::sdk::GmodPath>& primaryItem,
        const std::optional<dnv::vista::sdk::GmodPath>& secondaryItem,
        const std::vector<std::pair<dnv::vista::sdk::CodebookName, std::string>>& tags,
        bool verbose);

    [[nodiscard]] LocalIdBuildResult buildLocalId(
        dnv::vista::sdk::VisVersion version,
        const std::optional<dnv::vista::sdk::GmodPath>& primaryItem,
        const std::optional<dnv::vista::sdk::GmodPath>& secondaryItem,
        const std::vector<std::pair<dnv::vista::sdk::CodebookName, std::string>>& tags,
        bool verbose);

    namespace LocalIdConvertErrorType
    {
        inline constexpr std::string_view CONVERSION_FAILED = "CONVERSION_FAILED";
        inline constexpr std::string_view VALIDATION_ERROR = "VALIDATION_ERROR";
    } // namespace LocalIdConvertErrorType

    struct LocalIdConvertResult
    {
        std::optional<dnv::vista::sdk::LocalIdBuilder> builder;
        dnv::vista::sdk::ParsingErrors errors;
    };

    [[nodiscard]] LocalIdConvertResult convertLocalId(
        const dnv::vista::sdk::LocalIdBuilder& builder, dnv::vista::sdk::VisVersion targetVersion);
} // namespace viscore::id
