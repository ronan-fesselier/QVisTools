#include "DataChannelType.h"

#include <dnv/vista/sdk/utils/StringUtils.h>

#include <cmath>
#include <exception>

namespace viscore::datachannel
{
    using dnv::vista::sdk::transport::datachannel::DataChannelType;

    DataChannelTypeBuildResult buildDataChannelType(const DataChannelTypeFields& fields)
    {
        std::vector<dnv::vista::sdk::ParsingErrors::ErrorEntry> errors;

        if (dnv::vista::sdk::string::isNullOrWhiteSpace(fields.type))
        {
            errors.push_back({ std::string{ DataChannelTypeBuildErrorType::INVALID_TYPE }, "Type must not be empty" });
        }

        if (fields.updateCycle.has_value() && !std::isfinite(*fields.updateCycle))
        {
            errors.push_back({ std::string{ DataChannelTypeBuildErrorType::INVALID_UPDATE_CYCLE },
                               "UpdateCycle must be a finite number" });
        }

        if (fields.calculationPeriod.has_value() && !std::isfinite(*fields.calculationPeriod))
        {
            errors.push_back({ std::string{ DataChannelTypeBuildErrorType::INVALID_CALCULATION_PERIOD },
                               "CalculationPeriod must be a finite number" });
        }

        if (!errors.empty())
        {
            return { std::nullopt, dnv::vista::sdk::ParsingErrors{ std::move(errors) } };
        }

        try
        {
            return { DataChannelType{ fields.type, fields.updateCycle, fields.calculationPeriod },
                     dnv::vista::sdk::ParsingErrors{ {} } };
        }
        catch (const std::exception& e)
        {
            return { std::nullopt,
                     dnv::vista::sdk::ParsingErrors{
                         { { std::string{ DataChannelTypeBuildErrorType::VALIDATION_ERROR }, e.what() } } } };
        }
    }
} // namespace viscore::datachannel
