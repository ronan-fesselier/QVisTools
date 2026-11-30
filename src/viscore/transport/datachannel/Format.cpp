#include "Format.h"

#include <dnv/vista/sdk/utils/StringUtils.h>

#include <exception>

namespace viscore::datachannel
{
    using dnv::vista::sdk::transport::datachannel::Format;

    FormatBuildResult buildFormat(const FormatFields& fields)
    {
        if (dnv::vista::sdk::string::isNullOrWhiteSpace(fields.type))
        {
            return { std::nullopt,
                     dnv::vista::sdk::ParsingErrors{
                         { { std::string{ FormatBuildErrorType::INVALID_TYPE }, "Type must not be empty" } } } };
        }

        try
        {
            return { Format{ fields.type, fields.restriction }, dnv::vista::sdk::ParsingErrors{ {} } };
        }
        catch (const std::exception& e)
        {
            return { std::nullopt,
                     dnv::vista::sdk::ParsingErrors{
                         { { std::string{ FormatBuildErrorType::VALIDATION_ERROR }, e.what() } } } };
        }
    }
} // namespace viscore::datachannel
