#include "DataChannelId.h"

#include "viscore/transport/StringNormalization.h"

#include <dnv/vista/sdk/utils/StringUtils.h>

#include <exception>

namespace viscore::datachannel
{
    using dnv::vista::sdk::LocalId;
    using dnv::vista::sdk::transport::datachannel::DataChannelId;
    using dnv::vista::sdk::transport::datachannel::NameObject;
    using viscore::transport::nonEmpty;

    DataChannelIdBuildResult buildDataChannelId(const DataChannelIdFields& fields)
    {
        std::vector<dnv::vista::sdk::ParsingErrors::ErrorEntry> errors;

        const auto localId{ LocalId::fromString(fields.localId) };
        if (!localId.has_value())
        {
            errors.push_back({ std::string{ DataChannelIdBuildErrorType::INVALID_LOCAL_ID },
                               "'" + fields.localId + "' is not a valid Local ID" });
        }

        if (fields.nameObject.has_value() && dnv::vista::sdk::string::isNullOrWhiteSpace(fields.nameObject->namingRule))
        {
            errors.push_back(
                { std::string{ DataChannelIdBuildErrorType::INVALID_NAMING_RULE }, "NamingRule must not be empty" });
        }

        if (!errors.empty())
        {
            return { std::nullopt, dnv::vista::sdk::ParsingErrors{ std::move(errors) } };
        }

        try
        {
            std::optional<NameObject> nameObject;
            if (fields.nameObject.has_value())
            {
                nameObject = NameObject{ fields.nameObject->namingRule, fields.nameObject->customNameObjects };
            }

            return { DataChannelId{ *localId, nonEmpty(fields.shortId), std::move(nameObject) },
                     dnv::vista::sdk::ParsingErrors{ {} } };
        }
        catch (const std::exception& e)
        {
            return { std::nullopt,
                     dnv::vista::sdk::ParsingErrors{
                         { { std::string{ DataChannelIdBuildErrorType::VALIDATION_ERROR }, e.what() } } } };
        }
    }
} // namespace viscore::datachannel
