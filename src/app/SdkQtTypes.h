#pragma once

#include <QMetaType>

namespace dnv::vista::sdk
{
    class GmodNode;
} // namespace dnv::vista::sdk

namespace viscore::gmod
{
    class PmodNode;
} // namespace viscore::gmod

Q_DECLARE_OPAQUE_POINTER(const dnv::vista::sdk::GmodNode*)
Q_DECLARE_METATYPE(const dnv::vista::sdk::GmodNode*)

Q_DECLARE_OPAQUE_POINTER(const viscore::gmod::PmodNode*)
Q_DECLARE_METATYPE(const viscore::gmod::PmodNode*)
