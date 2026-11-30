#include "Restriction.h"

#include "viscore/transport/StringNormalization.h"

#include <cmath>
#include <exception>

namespace viscore::datachannel
{
    using dnv::vista::sdk::transport::datachannel::Restriction;
    using viscore::transport::nonEmpty;

    namespace
    {
        bool isFinite(const std::optional<double>& value)
        {
            return !value.has_value() || std::isfinite(*value);
        }

        std::optional<Restriction::WhiteSpace> toWhiteSpace(const std::optional<std::string>& value)
        {
            if (!value.has_value())
            {
                return std::nullopt;
            }
            if (*value == "Preserve")
            {
                return Restriction::WhiteSpace::Preserve;
            }
            if (*value == "Replace")
            {
                return Restriction::WhiteSpace::Replace;
            }
            if (*value == "Collapse")
            {
                return Restriction::WhiteSpace::Collapse;
            }
            return std::nullopt;
        }
    } // namespace

    RestrictionBuildResult buildRestriction(const RestrictionFields& fields)
    {
        std::vector<dnv::vista::sdk::ParsingErrors::ErrorEntry> errors;

        if (!isFinite(fields.maxExclusive))
        {
            errors.push_back({ std::string{ RestrictionBuildErrorType::INVALID_MAX_EXCLUSIVE },
                               "MaxExclusive must be a finite number" });
        }
        if (!isFinite(fields.maxInclusive))
        {
            errors.push_back({ std::string{ RestrictionBuildErrorType::INVALID_MAX_INCLUSIVE },
                               "MaxInclusive must be a finite number" });
        }
        if (!isFinite(fields.minExclusive))
        {
            errors.push_back({ std::string{ RestrictionBuildErrorType::INVALID_MIN_EXCLUSIVE },
                               "MinExclusive must be a finite number" });
        }
        if (!isFinite(fields.minInclusive))
        {
            errors.push_back({ std::string{ RestrictionBuildErrorType::INVALID_MIN_INCLUSIVE },
                               "MinInclusive must be a finite number" });
        }

        if (fields.minInclusive.has_value() && fields.maxInclusive.has_value() &&
            *fields.minInclusive > *fields.maxInclusive)
        {
            errors.push_back({ std::string{ RestrictionBuildErrorType::INVALID_BOUND_ORDER },
                               "MinInclusive must be less than or equal to MaxInclusive" });
        }

        if (fields.minExclusive.has_value() && fields.maxExclusive.has_value() &&
            *fields.minExclusive >= *fields.maxExclusive)
        {
            errors.push_back({ std::string{ RestrictionBuildErrorType::INVALID_BOUND_ORDER },
                               "MinExclusive must be less than MaxExclusive" });
        }

        if (fields.minLength.has_value() && fields.maxLength.has_value() && *fields.minLength > *fields.maxLength)
        {
            errors.push_back({ std::string{ RestrictionBuildErrorType::INVALID_LENGTH_ORDER },
                               "MinLength must be less than or equal to MaxLength" });
        }

        const auto whiteSpace{ toWhiteSpace(fields.whiteSpace) };
        if (fields.whiteSpace.has_value() && !whiteSpace.has_value())
        {
            errors.push_back({ std::string{ RestrictionBuildErrorType::INVALID_WHITE_SPACE },
                               "'" + *fields.whiteSpace + "' is not a valid WhiteSpace value" });
        }

        if (!errors.empty())
        {
            return { std::nullopt, dnv::vista::sdk::ParsingErrors{ std::move(errors) } };
        }

        Restriction restriction;

        try
        {
            restriction.setTotalDigits(fields.totalDigits);
        }
        catch (const std::exception& e)
        {
            errors.push_back({ std::string{ RestrictionBuildErrorType::INVALID_TOTAL_DIGITS }, e.what() });
        }

        try
        {
            restriction.setPattern(nonEmpty(fields.pattern));
        }
        catch (const std::exception& e)
        {
            errors.push_back({ std::string{ RestrictionBuildErrorType::INVALID_PATTERN }, e.what() });
        }

        if (!errors.empty())
        {
            return { std::nullopt, dnv::vista::sdk::ParsingErrors{ std::move(errors) } };
        }

        try
        {
            restriction.setEnumeration(fields.enumeration);
            restriction.setFractionDigits(fields.fractionDigits);
            restriction.setLength(fields.length);
            restriction.setMaxExclusive(fields.maxExclusive);
            restriction.setMaxInclusive(fields.maxInclusive);
            restriction.setMaxLength(fields.maxLength);
            restriction.setMinExclusive(fields.minExclusive);
            restriction.setMinInclusive(fields.minInclusive);
            restriction.setMinLength(fields.minLength);
            restriction.setWhiteSpace(whiteSpace);

            return { restriction, dnv::vista::sdk::ParsingErrors{ {} } };
        }
        catch (const std::exception& e)
        {
            return { std::nullopt,
                     dnv::vista::sdk::ParsingErrors{
                         { { std::string{ RestrictionBuildErrorType::VALIDATION_ERROR }, e.what() } } } };
        }
    }
} // namespace viscore::datachannel
