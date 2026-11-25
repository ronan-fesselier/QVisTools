#include "LocalId.h"

#include <dnv/vista/sdk/core/Codebooks.h>
#include <dnv/vista/sdk/core/GmodPath.h>
#include <dnv/vista/sdk/core/LocalId.h>
#include <dnv/vista/sdk/core/VIS.h>

#include <exception>
#include <utility>

namespace viscore::id
{
    LocalIdBuilderResult buildLocalIdBuilder(
        dnv::vista::sdk::VisVersion version,
        const std::optional<dnv::vista::sdk::GmodPath>& primaryItem,
        const std::optional<dnv::vista::sdk::GmodPath>& secondaryItem,
        const std::vector<std::pair<dnv::vista::sdk::CodebookName, std::string>>& tags,
        bool verbose)
    {
        const auto& codebooks{ dnv::vista::sdk::VIS::instance().codebooks(version) };

        auto builder{ dnv::vista::sdk::LocalIdBuilder::create(version).withVerboseMode(verbose) };

        if (primaryItem.has_value())
        {
            builder = std::move(builder).withPrimaryItem(*primaryItem);
        }

        if (secondaryItem.has_value())
        {
            builder = std::move(builder).withSecondaryItem(*secondaryItem);
        }

        std::vector<dnv::vista::sdk::ParsingErrors::ErrorEntry> errors;
        for (const auto& [name, text] : tags)
        {
            const auto tag{ codebooks[name].createTag(text) };
            if (!tag.has_value())
            {
                errors.push_back({ std::string{ LocalIdBuildErrorType::INVALID_TAG },
                                   "The value '" + text + "' is not valid for codebook " +
                                       std::string{ dnv::vista::sdk::CodebookNames::toString(name) } });
                continue;
            }
            builder = std::move(builder).withMetadataTag(*tag);
        }

        if (!errors.empty())
        {
            return { std::nullopt, dnv::vista::sdk::ParsingErrors{ std::move(errors) } };
        }

        return { std::move(builder), dnv::vista::sdk::ParsingErrors{ {} } };
    }

    LocalIdBuildResult buildLocalId(
        dnv::vista::sdk::VisVersion version,
        const std::optional<dnv::vista::sdk::GmodPath>& primaryItem,
        const std::optional<dnv::vista::sdk::GmodPath>& secondaryItem,
        const std::vector<std::pair<dnv::vista::sdk::CodebookName, std::string>>& tags,
        bool verbose)
    {
        auto builderResult{ buildLocalIdBuilder(version, primaryItem, secondaryItem, tags, verbose) };
        if (!builderResult.builder.has_value())
        {
            return { std::nullopt, std::move(builderResult.errors) };
        }

        try
        {
            const auto localId{ builderResult.builder->build() };
            return { localId.toString(), dnv::vista::sdk::ParsingErrors{ {} } };
        }
        catch (const std::exception& e)
        {
            return { std::nullopt,
                     dnv::vista::sdk::ParsingErrors{
                         { { std::string{ LocalIdBuildErrorType::VALIDATION_ERROR }, e.what() } } } };
        }
    }

    LocalIdConvertResult convertLocalId(
        const dnv::vista::sdk::LocalIdBuilder& builder, dnv::vista::sdk::VisVersion targetVersion)
    {
        try
        {
            const auto& vis{ dnv::vista::sdk::VIS::instance() };

            auto converted{ vis.convertLocalId(builder, targetVersion) };
            if (!converted.has_value())
            {
                return { std::nullopt,
                         dnv::vista::sdk::ParsingErrors{
                             { { std::string{ LocalIdConvertErrorType::CONVERSION_FAILED },
                                 "This Local ID could not be converted to the target VIS version" } } } };
            }

            return { std::move(converted), dnv::vista::sdk::ParsingErrors{ {} } };
        }
        catch (const std::exception& e)
        {
            return { std::nullopt,
                     dnv::vista::sdk::ParsingErrors{
                         { { std::string{ LocalIdConvertErrorType::VALIDATION_ERROR }, e.what() } } } };
        }
    }
} // namespace viscore::id
