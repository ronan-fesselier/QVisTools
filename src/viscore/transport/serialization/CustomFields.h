#pragma once

#include <dnv/vista/sdk/transport/serialization/json/SerializableDocument.h>

#include <optional>

namespace viscore::transport
{
    using CustomFields = std::optional<dnv::vista::sdk::transport::serialization::json::SerializableDocument>;
} // namespace viscore::transport
