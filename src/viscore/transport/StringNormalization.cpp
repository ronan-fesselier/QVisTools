#include "StringNormalization.h"

#include <dnv/vista/sdk/utils/StringUtils.h>

namespace viscore::transport
{
    std::optional<std::string> nonEmpty(const std::optional<std::string>& value)
    {
        if (!value.has_value() || dnv::vista::sdk::string::isNullOrWhiteSpace(*value))
        {
            return std::nullopt;
        }
        return value;
    }
} // namespace viscore::transport
