#pragma once

#include <QMetaType>

#include <vector>

namespace dnv::vista::sdk
{
    class GmodNode;
    class MetadataTag;
} // namespace dnv::vista::sdk

namespace viscore::gmod
{
    class PmodNode;
} // namespace viscore::gmod

Q_DECLARE_OPAQUE_POINTER(const dnv::vista::sdk::GmodNode*)
Q_DECLARE_METATYPE(const dnv::vista::sdk::GmodNode*)

Q_DECLARE_OPAQUE_POINTER(const std::vector<dnv::vista::sdk::MetadataTag>*)
Q_DECLARE_METATYPE(const std::vector<dnv::vista::sdk::MetadataTag>*)

Q_DECLARE_OPAQUE_POINTER(const viscore::gmod::PmodNode*)
Q_DECLARE_METATYPE(const viscore::gmod::PmodNode*)
