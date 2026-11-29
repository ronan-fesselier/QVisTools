#include "Range.h"

#include <cmath>
#include <exception>

namespace viscore::datachannel
{
    using dnv::vista::sdk::transport::datachannel::Range;

    RangeBuildResult buildRange(const RangeFields& fields)
    {
        std::vector<dnv::vista::sdk::ParsingErrors::ErrorEntry> errors;

        if (!std::isfinite(fields.low) || !std::isfinite(fields.high))
        {
            errors.push_back(
                { std::string{ RangeBuildErrorType::INVALID_BOUND }, "Range bounds must be finite numbers" });
        }
        else if (fields.low > fields.high)
        {
            errors.push_back({ std::string{ RangeBuildErrorType::LOW_GREATER_THAN_HIGH },
                               "Range low (" + std::to_string(fields.low) + ") must be less than or equal to high (" +
                                   std::to_string(fields.high) + ")" });
        }

        if (!errors.empty())
        {
            return { std::nullopt, dnv::vista::sdk::ParsingErrors{ std::move(errors) } };
        }

        try
        {
            return { Range{ fields.low, fields.high }, dnv::vista::sdk::ParsingErrors{ {} } };
        }
        catch (const std::exception& e)
        {
            return { std::nullopt,
                     dnv::vista::sdk::ParsingErrors{
                         { { std::string{ RangeBuildErrorType::VALIDATION_ERROR }, e.what() } } } };
        }
    }
} // namespace viscore::datachannel
