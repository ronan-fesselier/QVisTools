#include "Property.h"

#include "viscore/transport/StringNormalization.h"

namespace viscore::datachannel
{
    using dnv::vista::sdk::transport::datachannel::Property;
    using viscore::transport::nonEmpty;

    PropertyBuildResult buildProperty(const PropertyFields& fields)
    {
        std::vector<dnv::vista::sdk::ParsingErrors::ErrorEntry> errors;

        const auto isDecimal{ fields.format.type() == "Decimal" };
        if (isDecimal && !fields.range.has_value())
        {
            errors.push_back({ std::string{ PropertyBuildErrorType::MISSING_RANGE_FOR_DECIMAL },
                               "Range is required for Decimal format type" });
        }
        if (isDecimal && !fields.unit.has_value())
        {
            errors.push_back({ std::string{ PropertyBuildErrorType::MISSING_UNIT_FOR_DECIMAL },
                               "Unit is required for Decimal format type" });
        }
        if (fields.dataChannelType.isAlert() && !nonEmpty(fields.alertPriority).has_value())
        {
            errors.push_back({ std::string{ PropertyBuildErrorType::MISSING_ALERT_PRIORITY_FOR_ALERT },
                               "AlertPriority is required for Alert DataChannelType" });
        }

        if (!errors.empty())
        {
            return { std::nullopt, dnv::vista::sdk::ParsingErrors{ std::move(errors) } };
        }

        Property property{ fields.dataChannelType,
                           fields.format,
                           fields.range,
                           fields.unit,
                           nonEmpty(fields.qualityCoding),
                           nonEmpty(fields.alertPriority),
                           nonEmpty(fields.name),
                           nonEmpty(fields.remarks),
                           fields.customProperties };

        const auto validation{ property.validate() };
        if (!validation)
        {
            std::vector<dnv::vista::sdk::ParsingErrors::ErrorEntry> fallbackErrors;
            for (const auto& message : validation.errors())
            {
                fallbackErrors.push_back({ std::string{ PropertyBuildErrorType::REQUIRED_FIELD_MISSING }, message });
            }
            return { std::nullopt, dnv::vista::sdk::ParsingErrors{ std::move(fallbackErrors) } };
        }

        return { std::move(property), dnv::vista::sdk::ParsingErrors{ {} } };
    }
} // namespace viscore::datachannel
