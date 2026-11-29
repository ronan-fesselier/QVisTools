#include "Unit.h"

#include "viscore/transport/StringNormalization.h"

#include <dnv/vista/sdk/utils/StringUtils.h>

#include <exception>

namespace viscore::datachannel
{
    using dnv::vista::sdk::transport::datachannel::Unit;
    using viscore::transport::nonEmpty;

    UnitBuildResult buildUnit(const UnitFields& fields)
    {
        if (dnv::vista::sdk::string::isNullOrWhiteSpace(fields.unitSymbol))
        {
            return { std::nullopt,
                     dnv::vista::sdk::ParsingErrors{ { { std::string{ UnitBuildErrorType::INVALID_UNIT_SYMBOL },
                                                         "UnitSymbol must not be empty" } } } };
        }

        try
        {
            return { Unit{ fields.unitSymbol, nonEmpty(fields.quantityName), fields.customElements },
                     dnv::vista::sdk::ParsingErrors{ {} } };
        }
        catch (const std::exception& e)
        {
            return { std::nullopt,
                     dnv::vista::sdk::ParsingErrors{
                         { { std::string{ UnitBuildErrorType::VALIDATION_ERROR }, e.what() } } } };
        }
    }
} // namespace viscore::datachannel
