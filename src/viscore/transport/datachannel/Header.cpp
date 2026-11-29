#include "Header.h"

#include <dnv/vista/sdk/utils/StringUtils.h>

#include <exception>

namespace viscore::datachannel
{
    using dnv::vista::sdk::DateTimeOffset;
    using dnv::vista::sdk::transport::ShipId;
    using dnv::vista::sdk::transport::datachannel::ConfigurationReference;
    using dnv::vista::sdk::transport::datachannel::Header;
    using dnv::vista::sdk::transport::datachannel::VersionInformation;

    namespace
    {
        std::optional<std::string> nonEmpty(const std::optional<std::string>& value)
        {
            if (!value.has_value() || dnv::vista::sdk::string::isNullOrWhiteSpace(*value))
            {
                return std::nullopt;
            }
            return value;
        }
    } // namespace

    HeaderBuildResult buildHeader(const HeaderFields& fields)
    {
        std::vector<dnv::vista::sdk::ParsingErrors::ErrorEntry> errors;

        const auto shipId{ ShipId::fromString(fields.shipId) };
        if (!shipId.has_value())
        {
            errors.push_back({ std::string{ HeaderBuildErrorType::INVALID_SHIP_ID },
                               "'" + fields.shipId + "' is not a valid Ship ID" });
        }

        if (dnv::vista::sdk::string::isNullOrWhiteSpace(fields.configurationId))
        {
            errors.push_back({ std::string{ HeaderBuildErrorType::INVALID_CONFIGURATION_ID },
                               "Configuration ID must not be empty" });
        }

        const auto timeStamp{ DateTimeOffset::fromString(fields.configurationTimeStamp) };
        if (!timeStamp.has_value())
        {
            errors.push_back({ std::string{ HeaderBuildErrorType::INVALID_TIME_STAMP },
                               "'" + fields.configurationTimeStamp + "' is not a valid timestamp" });
        }

        std::optional<DateTimeOffset> dateCreated;
        if (const auto dateCreatedField{ nonEmpty(fields.dateCreated) }; dateCreatedField.has_value())
        {
            dateCreated = DateTimeOffset::fromString(*dateCreatedField);
            if (!dateCreated.has_value())
            {
                errors.push_back({ std::string{ HeaderBuildErrorType::INVALID_DATE_CREATED },
                                   "'" + *dateCreatedField + "' is not a valid date created" });
            }
        }

        if (!errors.empty())
        {
            return { std::nullopt, dnv::vista::sdk::ParsingErrors{ std::move(errors) } };
        }

        try
        {
            ConfigurationReference configurationReference{ fields.configurationId,
                                                           *timeStamp,
                                                           nonEmpty(fields.configurationVersion) };

            std::optional<VersionInformation> versionInformation;
            if (fields.versionInformation.has_value())
            {
                versionInformation = VersionInformation{ fields.versionInformation->namingRule,
                                                         fields.versionInformation->namingSchemeVersion,
                                                         nonEmpty(fields.versionInformation->referenceUrl) };
            }

            return { Header{ *shipId,
                             std::move(configurationReference),
                             std::move(versionInformation),
                             nonEmpty(fields.author),
                             dateCreated,
                             fields.customHeaders },
                     dnv::vista::sdk::ParsingErrors{ {} } };
        }
        catch (const std::exception& e)
        {
            return { std::nullopt,
                     dnv::vista::sdk::ParsingErrors{
                         { { std::string{ HeaderBuildErrorType::VALIDATION_ERROR }, e.what() } } } };
        }
    }
} // namespace viscore::datachannel
