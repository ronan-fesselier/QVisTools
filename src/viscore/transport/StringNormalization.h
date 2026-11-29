#pragma once

#include <optional>
#include <string>

namespace viscore::transport
{
    [[nodiscard]] std::optional<std::string> nonEmpty(const std::optional<std::string>& value);
} // namespace viscore::transport
