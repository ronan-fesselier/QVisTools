#pragma once

#include "viscore/transport/serialization/CustomFields.h"

#include <dnv/vista/sdk/core/ParsingErrors.h>
#include <dnv/vista/sdk/transport/datachannel/DataChannel.h>

#include <optional>
#include <string>
#include <string_view>

namespace viscore::datachannel
{
    namespace UnitBuildErrorType
    {
        inline constexpr std::string_view INVALID_UNIT_SYMBOL = "INVALID_UNIT_SYMBOL";
        inline constexpr std::string_view VALIDATION_ERROR = "VALIDATION_ERROR";
    } // namespace UnitBuildErrorType

    struct UnitFields
    {
        std::string unitSymbol;
        std::optional<std::string> quantityName;
        viscore::transport::CustomFields customElements;
    };

    struct UnitBuildResult
    {
        std::optional<dnv::vista::sdk::transport::datachannel::Unit> unit;
        dnv::vista::sdk::ParsingErrors errors;
    };

    [[nodiscard]] UnitBuildResult buildUnit(const UnitFields& fields);
} // namespace viscore::datachannel
