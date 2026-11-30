#include "Import.h"

#include "DataChannel.h"
#include "DataChannelId.h"
#include "DataChannelListPackage.h"
#include "DataChannelType.h"
#include "Format.h"
#include "Header.h"
#include "Property.h"
#include "Range.h"
#include "Restriction.h"
#include "Unit.h"

#include <dnv/vista/sdk/transport/serialization/json/datachannel/Extensions.h>

namespace viscore::datachannel
{
    namespace jdc = dnv::vista::sdk::transport::serialization::json::datachannel;

    namespace
    {
        RestrictionFields toRestrictionFields(const jdc::RestrictionDto& dto)
        {
            return { dto.enumeration,  dto.fractionDigits, dto.length,       dto.maxExclusive,
                     dto.maxInclusive, dto.maxLength,      dto.minExclusive, dto.minInclusive,
                     dto.minLength,    dto.pattern,        dto.totalDigits,  dto.whiteSpace };
        }

        std::string appendErrors(std::string message, const dnv::vista::sdk::ParsingErrors& errors)
        {
            if (!errors.hasErrors())
            {
                return message;
            }
            return message + " [" + errors.toString() + "]";
        }

        dnv::vista::sdk::transport::datachannel::DataChannel buildDataChannelFromDto(const jdc::DataChannelDto& dto)
        {
            std::optional<NameObjectFields> nameObjectFields;
            if (dto.dataChannelId.nameObject.has_value())
            {
                nameObjectFields = NameObjectFields{ dto.dataChannelId.nameObject->namingRule,
                                                     dto.dataChannelId.nameObject->customNameObjects };
            }

            auto dataChannelIdResult{ buildDataChannelId(
                { dto.dataChannelId.localId, dto.dataChannelId.shortId, nameObjectFields }) };
            if (!dataChannelIdResult.dataChannelId.has_value())
            {
                throw std::invalid_argument{ appendErrors("Invalid DataChannelId", dataChannelIdResult.errors) };
            }

            std::optional<dnv::vista::sdk::transport::datachannel::Restriction> restriction;
            if (dto.property.format.restriction.has_value())
            {
                auto restrictionResult{ buildRestriction(toRestrictionFields(*dto.property.format.restriction)) };
                if (!restrictionResult.restriction.has_value())
                {
                    throw std::invalid_argument{ appendErrors("Invalid Restriction", restrictionResult.errors) };
                }
                restriction = std::move(restrictionResult.restriction);
            }

            auto formatResult{ buildFormat({ dto.property.format.type, restriction }) };
            if (!formatResult.format.has_value())
            {
                throw std::invalid_argument{ appendErrors("Invalid Format", formatResult.errors) };
            }

            auto dataChannelTypeResult{ buildDataChannelType({ dto.property.dataChannelType.type,
                                                               dto.property.dataChannelType.updateCycle,
                                                               dto.property.dataChannelType.calculationPeriod }) };
            if (!dataChannelTypeResult.dataChannelType.has_value())
            {
                throw std::invalid_argument{ appendErrors("Invalid DataChannelType", dataChannelTypeResult.errors) };
            }

            std::optional<dnv::vista::sdk::transport::datachannel::Range> range;
            if (dto.property.range.has_value())
            {
                auto rangeResult{ buildRange({ dto.property.range->low, dto.property.range->high }) };
                if (!rangeResult.range.has_value())
                {
                    throw std::invalid_argument{ appendErrors("Invalid Range", rangeResult.errors) };
                }
                range = std::move(rangeResult.range);
            }

            std::optional<dnv::vista::sdk::transport::datachannel::Unit> unit;
            if (dto.property.unit.has_value())
            {
                auto unitResult{ buildUnit({ dto.property.unit->unitSymbol,
                                             dto.property.unit->quantityName,
                                             dto.property.unit->customElements }) };
                if (!unitResult.unit.has_value())
                {
                    throw std::invalid_argument{ appendErrors("Invalid Unit", unitResult.errors) };
                }
                unit = std::move(unitResult.unit);
            }

            auto propertyResult{ buildProperty({ std::move(*dataChannelTypeResult.dataChannelType),
                                                 std::move(*formatResult.format),
                                                 range,
                                                 unit,
                                                 dto.property.qualityCoding,
                                                 dto.property.alertPriority,
                                                 dto.property.name,
                                                 dto.property.remarks,
                                                 dto.property.customProperties }) };
            if (!propertyResult.property.has_value())
            {
                throw std::invalid_argument{ appendErrors("Invalid Property", propertyResult.errors) };
            }

            auto dataChannelResult{ buildDataChannel(
                { std::move(*dataChannelIdResult.dataChannelId), std::move(*propertyResult.property) }) };
            if (!dataChannelResult.dataChannel.has_value())
            {
                throw std::invalid_argument{ appendErrors("Invalid DataChannel", dataChannelResult.errors) };
            }

            return std::move(*dataChannelResult.dataChannel);
        }
    } // namespace

    ImportResult importDataChannelList(std::string_view json)
    {
        auto dtoOpt{ jdc::fromJsonString(json) };
        if (!dtoOpt.has_value())
        {
            return { std::nullopt, {}, { "Failed to parse DataChannelList JSON" } };
        }

        const auto& packageDto{ dtoOpt->package };
        const auto& headerDto{ packageDto.header };

        std::optional<HeaderVersionInformation> versionInformationFields;
        if (headerDto.versionInformation.has_value())
        {
            versionInformationFields = HeaderVersionInformation{ headerDto.versionInformation->namingRule,
                                                                 headerDto.versionInformation->namingSchemeVersion,
                                                                 headerDto.versionInformation->referenceUrl };
        }

        auto headerResult{ buildHeader({ headerDto.shipId,
                                         headerDto.dataChannelListId.id,
                                         headerDto.dataChannelListId.version,
                                         headerDto.dataChannelListId.timeStamp,
                                         versionInformationFields,
                                         headerDto.author,
                                         headerDto.dateCreated,
                                         headerDto.customHeaders }) };
        if (!headerResult.header.has_value())
        {
            std::vector<std::string> fatalErrors;
            for (const auto& error : headerResult.errors)
            {
                fatalErrors.push_back(error.type + ": " + error.message);
            }
            return { std::nullopt, {}, std::move(fatalErrors) };
        }

        std::vector<dnv::vista::sdk::transport::datachannel::DataChannel> dataChannels;
        std::vector<ImportSkippedDataChannel> skippedDataChannels;

        for (std::size_t i{ 0 }; i < packageDto.dataChannelList.dataChannels.size(); ++i)
        {
            const auto& dataChannelDto{ packageDto.dataChannelList.dataChannels[i] };
            try
            {
                dataChannels.push_back(buildDataChannelFromDto(dataChannelDto));
            }
            catch (const std::exception& e)
            {
                const auto label{ dataChannelDto.dataChannelId.shortId.value_or(dataChannelDto.dataChannelId.localId) };
                skippedDataChannels.push_back({ i, label, e.what() });
            }
        }

        auto packageResult{ buildDataChannelListPackage({ std::move(*headerResult.header), std::move(dataChannels) }) };
        if (!packageResult.package.has_value())
        {
            std::vector<std::string> fatalErrors;
            for (const auto& error : packageResult.errors)
            {
                fatalErrors.push_back(error.type + ": " + error.message);
            }
            return { std::nullopt, std::move(skippedDataChannels), std::move(fatalErrors) };
        }

        return { std::move(*packageResult.package), std::move(skippedDataChannels), {} };
    }
} // namespace viscore::datachannel
