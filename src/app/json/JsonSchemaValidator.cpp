#include "JsonSchemaValidator.h"

#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>

#include <algorithm>
#include <cmath>
#include <set>
#include <stdexcept>

namespace qvistools::json
{
    namespace
    {
        constexpr auto KEY_SCHEMA{ "$schema" };
        constexpr auto KEY_REF{ "$ref" };
        constexpr auto KEY_ANCHOR{ "$anchor" };

        constexpr auto KEY_TITLE{ "title" };
        constexpr auto KEY_DESCRIPTION{ "description" };

        constexpr auto KEY_TYPE{ "type" };
        constexpr auto KEY_ENUM{ "enum" };
        constexpr auto KEY_CONST{ "const" };

        constexpr auto KEY_PROPERTIES{ "properties" };
        constexpr auto KEY_PATTERN_PROPERTIES{ "patternProperties" };
        constexpr auto KEY_ADDITIONAL_PROPERTIES{ "additionalProperties" };
        constexpr auto KEY_REQUIRED{ "required" };
        constexpr auto KEY_MIN_PROPERTIES{ "minProperties" };
        constexpr auto KEY_MAX_PROPERTIES{ "maxProperties" };
        constexpr auto KEY_DEPENDENT_SCHEMAS{ "dependentSchemas" };
        constexpr auto KEY_DEPENDENT_REQUIRED{ "dependentRequired" };

        constexpr auto KEY_ITEMS{ "items" };
        constexpr auto KEY_PREFIX_ITEMS{ "prefixItems" };
        constexpr auto KEY_MIN_ITEMS{ "minItems" };
        constexpr auto KEY_MAX_ITEMS{ "maxItems" };
        constexpr auto KEY_UNIQUE_ITEMS{ "uniqueItems" };
        constexpr auto KEY_CONTAINS{ "contains" };
        constexpr auto KEY_MIN_CONTAINS{ "minContains" };
        constexpr auto KEY_MAX_CONTAINS{ "maxContains" };

        constexpr auto KEY_MIN_LENGTH{ "minLength" };
        constexpr auto KEY_MAX_LENGTH{ "maxLength" };
        constexpr auto KEY_PATTERN{ "pattern" };
        constexpr auto KEY_FORMAT{ "format" };
        constexpr auto FORMAT_DATE_TIME{ "date-time" };

        constexpr auto KEY_MINIMUM{ "minimum" };
        constexpr auto KEY_MAXIMUM{ "maximum" };
        constexpr auto KEY_EXCLUSIVE_MINIMUM{ "exclusiveMinimum" };
        constexpr auto KEY_EXCLUSIVE_MAXIMUM{ "exclusiveMaximum" };
        constexpr auto KEY_MULTIPLE_OF{ "multipleOf" };

        constexpr auto KEY_ALL_OF{ "allOf" };
        constexpr auto KEY_ANY_OF{ "anyOf" };
        constexpr auto KEY_ONE_OF{ "oneOf" };
        constexpr auto KEY_NOT{ "not" };
        constexpr auto KEY_IF{ "if" };
        constexpr auto KEY_THEN{ "then" };
        constexpr auto KEY_ELSE{ "else" };

        bool isNumeric(const QJsonValue& node) noexcept
        {
            return node.isDouble();
        }

        double asDouble(const QJsonValue& node) noexcept
        {
            return node.toDouble();
        }

        QString numberToString(double value)
        {
            if (value == std::floor(value) && std::fabs(value) < 1e15)
            {
                return QString::number(static_cast<qint64>(value));
            }
            return QString::number(value);
        }

        QString describeType(const QJsonValue& node) noexcept
        {
            switch (node.type())
            {
                case QJsonValue::Null:
                case QJsonValue::Undefined:
                    return QStringLiteral("null");
                case QJsonValue::Bool:
                    return QStringLiteral("boolean");
                case QJsonValue::Double:
                    return node.toDouble() == std::trunc(node.toDouble()) ? QStringLiteral("integer")
                                                                          : QStringLiteral("number");
                case QJsonValue::String:
                    return QStringLiteral("string");
                case QJsonValue::Array:
                    return QStringLiteral("array");
                case QJsonValue::Object:
                    return QStringLiteral("object");
            }
            return QStringLiteral("unknown");
        }

        bool matchesJsonType(const QJsonValue& node, const QString& expectedType) noexcept
        {
            switch (node.type())
            {
                case QJsonValue::Null:
                case QJsonValue::Undefined:
                    return expectedType == QStringLiteral("null");
                case QJsonValue::Bool:
                    return expectedType == QStringLiteral("boolean");
                case QJsonValue::Double:
                    if (expectedType == QStringLiteral("number"))
                    {
                        return true;
                    }
                    if (expectedType == QStringLiteral("integer"))
                    {
                        return node.toDouble() == std::trunc(node.toDouble());
                    }
                    return false;
                case QJsonValue::String:
                    return expectedType == QStringLiteral("string");
                case QJsonValue::Array:
                    return expectedType == QStringLiteral("array");
                case QJsonValue::Object:
                    return expectedType == QStringLiteral("object");
            }
            return false;
        }

        QString appendSegment(const QString& path, const QString& segment)
        {
            return path + QLatin1Char{ '/' } + segment;
        }

        QString appendIndex(const QString& path, std::size_t index)
        {
            return appendSegment(path, QString::number(index));
        }

        std::size_t sizeOf(const QJsonValue& node) noexcept
        {
            if (node.isArray())
            {
                return static_cast<std::size_t>(node.toArray().size());
            }
            if (node.isObject())
            {
                return static_cast<std::size_t>(node.toObject().size());
            }
            return 0;
        }
    } // namespace

    ValidationError::ValidationError(const ErrorEntry& entry)
        : m_error{ entry }
    {}

    ValidationError::ValidationError(
        QString path, QString message, QString constraint, QString expectedValue, QString actualValue)
        : m_error{ std::move(path),
                   std::move(message),
                   std::move(constraint),
                   std::move(expectedValue),
                   std::move(actualValue) }
    {}

    QString ValidationError::toString() const
    {
        QString result{ QStringLiteral("Validation error at path '%1': %2").arg(m_error.path, m_error.message) };

        if (!m_error.constraint.isEmpty())
        {
            result += QStringLiteral(" (constraint: %1").arg(m_error.constraint);
            if (!m_error.expectedValue.isEmpty())
            {
                result += QStringLiteral(", expected: %1").arg(m_error.expectedValue);
            }
            if (!m_error.actualValue.isEmpty())
            {
                result += QStringLiteral(", actual: %1").arg(m_error.actualValue);
            }
            result += QLatin1Char{ ')' };
        }

        return result;
    }

    ValidationResult::ValidationResult(std::vector<ValidationError> errors)
        : m_errors{ std::move(errors) }
    {}

    const ValidationError& ValidationResult::error(std::size_t index) const
    {
        if (index >= m_errors.size())
        {
            throw std::out_of_range{ "ValidationResult error index out of range" };
        }
        return m_errors[index];
    }

    QString ValidationResult::errorSummary() const
    {
        if (m_errors.empty())
        {
            return QStringLiteral("No validation errors");
        }

        QString result{ QStringLiteral("Validation failed with %1 error(s):\n").arg(m_errors.size()) };
        for (std::size_t i{ 0 }; i < m_errors.size(); ++i)
        {
            result += QStringLiteral("  %1. %2\n").arg(i + 1).arg(m_errors[i].toString());
        }
        return result;
    }

    void ValidationResult::addError(const ValidationError::ErrorEntry& entry)
    {
        m_errors.emplace_back(entry);
    }

    void ValidationResult::addError(const ValidationError& error)
    {
        m_errors.push_back(error);
    }

    void ValidationResult::addError(
        const QString& path,
        const QString& message,
        const QString& constraint,
        const QString& expectedValue,
        const QString& actualValue)
    {
        m_errors.emplace_back(path, message, constraint, expectedValue, actualValue);
    }

    JsonSchemaValidator::JsonSchemaValidator(const QJsonValue& schema)
        : JsonSchemaValidator{ schema, Options{} }
    {}

    JsonSchemaValidator::JsonSchemaValidator(const QJsonValue& schema, const Options& options)
        : m_schema{ schema },
          m_schemaLoaded{ true },
          m_strictMode{ options.strictMode },
          m_maxDepth{ options.maxDepth }
    {
        detectDraft();
        buildAnchorIndex();
    }

    bool JsonSchemaValidator::load(const QJsonValue& schema)
    {
        if (!schema.isObject() && !schema.isBool())
        {
            return false;
        }

        m_schema = schema;
        m_schemaLoaded = true;
        m_refCache.clear();
        detectDraft();
        buildAnchorIndex();
        return true;
    }

    bool JsonSchemaValidator::load(const QString& schemaJson)
    {
        QJsonParseError parseError{};
        const auto document{ QJsonDocument::fromJson(schemaJson.toUtf8(), &parseError) };
        if (parseError.error != QJsonParseError::NoError)
        {
            return false;
        }

        return load(document.isArray() ? QJsonValue{ document.array() } : QJsonValue{ document.object() });
    }

    void JsonSchemaValidator::clear()
    {
        m_schema = QJsonValue{};
        m_schemaLoaded = false;
        m_refCache.clear();
        m_anchorIndex.clear();
        m_schemaDraft = SchemaDraft::Unknown;
    }

    ValidationResult JsonSchemaValidator::validate(const QJsonValue& document) const
    {
        if (!m_schemaLoaded)
        {
            throw std::runtime_error{ "No schema loaded for validation" };
        }

        ValidationResult result;
        validateNode(document, m_schema, QString{}, result, 0);
        return result;
    }

    QString JsonSchemaValidator::version() const
    {
        if (!m_schemaLoaded || !m_schema.isObject())
        {
            return {};
        }
        return m_schema.toObject().value(QLatin1String{ KEY_SCHEMA }).toString();
    }

    QString JsonSchemaValidator::draftString() const
    {
        if (!m_schemaLoaded)
        {
            return {};
        }
        return draftToString();
    }

    QString JsonSchemaValidator::title() const
    {
        if (!m_schemaLoaded || !m_schema.isObject())
        {
            return {};
        }
        return m_schema.toObject().value(QLatin1String{ KEY_TITLE }).toString();
    }

    QString JsonSchemaValidator::description() const
    {
        if (!m_schemaLoaded || !m_schema.isObject())
        {
            return {};
        }
        return m_schema.toObject().value(QLatin1String{ KEY_DESCRIPTION }).toString();
    }

    void JsonSchemaValidator::validateNode(
        const QJsonValue& document,
        const QJsonValue& schema,
        const QString& path,
        ValidationResult& result,
        std::size_t currentDepth) const
    {
        if (m_maxDepth > 0 && currentDepth > m_maxDepth)
        {
            result.addError(
                path,
                QStringLiteral("Maximum validation depth exceeded (possible circular $ref)"),
                QStringLiteral("maxDepth"),
                QString::number(m_maxDepth),
                QString::number(currentDepth));
            return;
        }

        if (schema.isBool())
        {
            if (!schema.toBool())
            {
                result.addError(
                    path, QStringLiteral("Value rejected by boolean schema 'false'"), QStringLiteral("boolean-schema"));
            }
            return;
        }

        if (!schema.isObject())
        {
            return;
        }

        const auto schemaObject{ schema.toObject() };

        if (const auto refValue{ schemaObject.value(QLatin1String{ KEY_REF }) }; refValue.isString())
        {
            const auto ref{ refValue.toString() };
            if (!referenceExists(ref))
            {
                result.addError(
                    path,
                    QStringLiteral("Could not resolve reference: %1").arg(ref),
                    QLatin1String{ KEY_REF },
                    ref,
                    QStringLiteral("unresolved"));
                return;
            }
            const auto resolvedSchema{ resolveReference(ref) };
            validateNode(document, resolvedSchema, path, result, currentDepth + 1);
            return;
        }

        validateType(document, schema, path, result);
        validateEnum(document, schema, path, result);
        validateConst(document, schema, path, result);

        validateAllOf(document, schema, path, result, currentDepth);
        validateAnyOf(document, schema, path, result, currentDepth);
        validateOneOf(document, schema, path, result, currentDepth);
        validateNot(document, schema, path, result, currentDepth);
        validateIfThenElse(document, schema, path, result, currentDepth);

        if (document.isObject())
        {
            validateObject(document, schema, path, result, currentDepth);
        }
        else if (document.isArray())
        {
            validateArray(document, schema, path, result, currentDepth);
        }
        else if (document.isString())
        {
            validateStringConstraints(document, schema, path, result);
        }
        else if (document.isDouble())
        {
            validateNumericConstraints(document, schema, path, result);
        }
    }

    void JsonSchemaValidator::validateType(
        const QJsonValue& document, const QJsonValue& schema, const QString& path, ValidationResult& result) const
    {
        const auto typeValue{ schema.toObject().value(QLatin1String{ KEY_TYPE }) };
        if (typeValue.isUndefined())
        {
            return;
        }

        if (typeValue.isString())
        {
            const auto expected{ typeValue.toString() };
            if (!matchesJsonType(document, expected))
            {
                result.addError(
                    path, QStringLiteral("Type mismatch"), QLatin1String{ KEY_TYPE }, expected, describeType(document));
            }
            return;
        }

        if (typeValue.isArray())
        {
            bool matched{ false };
            QStringList expectedList;
            for (const auto& entry : typeValue.toArray())
            {
                if (!entry.isString())
                {
                    continue;
                }
                expectedList << entry.toString();
                if (matchesJsonType(document, entry.toString()))
                {
                    matched = true;
                }
            }

            if (!matched)
            {
                result.addError(
                    path,
                    QStringLiteral("Type mismatch"),
                    QLatin1String{ KEY_TYPE },
                    expectedList.join(QStringLiteral(", ")),
                    describeType(document));
            }
        }
    }

    void JsonSchemaValidator::validateRequired(
        const QJsonValue& document, const QJsonValue& schema, const QString& path, ValidationResult& result) const
    {
        const auto requiredValue{ schema.toObject().value(QLatin1String{ KEY_REQUIRED }) };
        if (!requiredValue.isArray())
        {
            return;
        }

        const auto documentObject{ document.toObject() };
        for (const auto& entry : requiredValue.toArray())
        {
            if (!entry.isString())
            {
                continue;
            }
            const auto propertyName{ entry.toString() };
            if (!documentObject.contains(propertyName))
            {
                result.addError(
                    path,
                    QStringLiteral("Missing required property: %1").arg(propertyName),
                    QLatin1String{ KEY_REQUIRED },
                    propertyName,
                    QStringLiteral("missing"));
            }
        }
    }

    void JsonSchemaValidator::validateProperties(
        const QJsonValue& document,
        const QJsonValue& schema,
        const QString& path,
        ValidationResult& result,
        std::size_t currentDepth) const
    {
        const auto propertiesValue{ schema.toObject().value(QLatin1String{ KEY_PROPERTIES }) };
        if (!propertiesValue.isObject())
        {
            return;
        }

        const auto documentObject{ document.toObject() };
        const auto propertiesObject{ propertiesValue.toObject() };
        for (auto it{ propertiesObject.constBegin() }; it != propertiesObject.constEnd(); ++it)
        {
            if (!documentObject.contains(it.key()))
            {
                continue;
            }

            validateNode(
                documentObject.value(it.key()), it.value(), appendSegment(path, it.key()), result, currentDepth + 1);
        }
    }

    void JsonSchemaValidator::validateNumericConstraints(
        const QJsonValue& document, const QJsonValue& schema, const QString& path, ValidationResult& result) const
    {
        if (!isNumeric(document))
        {
            return;
        }

        const double value{ asDouble(document) };
        const auto schemaObject{ schema.toObject() };

        if (const auto node{ schemaObject.value(QLatin1String{ KEY_MINIMUM }) }; isNumeric(node))
        {
            const double minimum{ asDouble(node) };
            if (value < minimum)
            {
                result.addError(
                    path,
                    QStringLiteral("Value is less than minimum"),
                    QLatin1String{ KEY_MINIMUM },
                    numberToString(minimum),
                    numberToString(value));
            }
        }

        if (const auto node{ schemaObject.value(QLatin1String{ KEY_EXCLUSIVE_MINIMUM }) }; isNumeric(node))
        {
            const double minimum{ asDouble(node) };
            if (value <= minimum)
            {
                result.addError(
                    path,
                    QStringLiteral("Value is not greater than exclusive minimum"),
                    QLatin1String{ KEY_EXCLUSIVE_MINIMUM },
                    numberToString(minimum),
                    numberToString(value));
            }
        }

        if (const auto node{ schemaObject.value(QLatin1String{ KEY_MAXIMUM }) }; isNumeric(node))
        {
            const double maximum{ asDouble(node) };
            if (value > maximum)
            {
                result.addError(
                    path,
                    QStringLiteral("Value exceeds maximum"),
                    QLatin1String{ KEY_MAXIMUM },
                    numberToString(maximum),
                    numberToString(value));
            }
        }

        if (const auto node{ schemaObject.value(QLatin1String{ KEY_EXCLUSIVE_MAXIMUM }) }; isNumeric(node))
        {
            const double maximum{ asDouble(node) };
            if (value >= maximum)
            {
                result.addError(
                    path,
                    QStringLiteral("Value is not less than exclusive maximum"),
                    QLatin1String{ KEY_EXCLUSIVE_MAXIMUM },
                    numberToString(maximum),
                    numberToString(value));
            }
        }

        if (const auto node{ schemaObject.value(QLatin1String{ KEY_MULTIPLE_OF }) }; isNumeric(node))
        {
            const double divisor{ asDouble(node) };
            if (divisor > 0.0)
            {
                const double quotient{ value / divisor };
                const double nearest{ std::round(quotient) };
                constexpr double epsilon{ 1e-9 };
                if (std::abs(quotient - nearest) > epsilon)
                {
                    result.addError(
                        path,
                        QStringLiteral("Value is not a multiple of %1").arg(numberToString(divisor)),
                        QLatin1String{ KEY_MULTIPLE_OF },
                        numberToString(divisor),
                        numberToString(value));
                }
            }
        }
    }

    void JsonSchemaValidator::validateStringConstraints(
        const QJsonValue& document, const QJsonValue& schema, const QString& path, ValidationResult& result) const
    {
        if (!document.isString())
        {
            return;
        }

        const auto strValue{ document.toString() };
        const auto length{ static_cast<std::size_t>(strValue.size()) };
        const auto schemaObject{ schema.toObject() };

        if (const auto node{ schemaObject.value(QLatin1String{ KEY_MIN_LENGTH }) }; node.isDouble())
        {
            const auto minLength{ static_cast<std::size_t>(node.toInt()) };
            if (length < minLength)
            {
                result.addError(
                    path,
                    QStringLiteral("String is shorter than minLength"),
                    QLatin1String{ KEY_MIN_LENGTH },
                    QString::number(minLength),
                    QString::number(length));
            }
        }

        if (const auto node{ schemaObject.value(QLatin1String{ KEY_MAX_LENGTH }) }; node.isDouble())
        {
            const auto maxLength{ static_cast<std::size_t>(node.toInt()) };
            if (length > maxLength)
            {
                result.addError(
                    path,
                    QStringLiteral("String exceeds maxLength"),
                    QLatin1String{ KEY_MAX_LENGTH },
                    QString::number(maxLength),
                    QString::number(length));
            }
        }

        if (const auto node{ schemaObject.value(QLatin1String{ KEY_PATTERN }) }; node.isString())
        {
            const auto pattern{ node.toString() };
            const QRegularExpression re{ pattern };
            if (!re.isValid())
            {
                result.addError(
                    path, QStringLiteral("Invalid regex pattern in schema"), QLatin1String{ KEY_PATTERN }, pattern);
            }
            else if (!re.match(strValue).hasMatch())
            {
                result.addError(
                    path,
                    QStringLiteral("String does not match pattern"),
                    QLatin1String{ KEY_PATTERN },
                    pattern,
                    strValue);
            }
        }

        if (const auto node{ schemaObject.value(QLatin1String{ KEY_FORMAT }) }; node.isString())
        {
            const auto format{ node.toString() };
            if (format == QLatin1String{ FORMAT_DATE_TIME })
            {
                if (!QDateTime::fromString(strValue, Qt::ISODateWithMs).isValid() &&
                    !QDateTime::fromString(strValue, Qt::ISODate).isValid())
                {
                    result.addError(
                        path,
                        QStringLiteral("String is not a valid date-time"),
                        QLatin1String{ KEY_FORMAT },
                        format,
                        strValue);
                }
            }
        }
    }

    void JsonSchemaValidator::validateEnum(
        const QJsonValue& document, const QJsonValue& schema, const QString& path, ValidationResult& result) const
    {
        const auto enumValue{ schema.toObject().value(QLatin1String{ KEY_ENUM }) };
        if (!enumValue.isArray())
        {
            return;
        }

        for (const auto& entry : enumValue.toArray())
        {
            if (entry == document)
            {
                return;
            }
        }

        result.addError(path, QStringLiteral("Value is not one of the allowed enum values"), QLatin1String{ KEY_ENUM });
    }

    void JsonSchemaValidator::validateConst(
        const QJsonValue& document, const QJsonValue& schema, const QString& path, ValidationResult& result) const
    {
        const auto schemaObject{ schema.toObject() };
        if (!schemaObject.contains(QLatin1String{ KEY_CONST }))
        {
            return;
        }

        if (document != schemaObject.value(QLatin1String{ KEY_CONST }))
        {
            result.addError(path, QStringLiteral("Value does not match const"), QLatin1String{ KEY_CONST });
        }
    }

    void JsonSchemaValidator::validateAdditionalProperties(
        const QJsonValue& document, const QJsonValue& schema, const QString& path, ValidationResult& result) const
    {
        if (!document.isObject())
        {
            return;
        }

        const auto schemaObject{ schema.toObject() };
        const auto additionalValue{ schemaObject.value(QLatin1String{ KEY_ADDITIONAL_PROPERTIES }) };

        std::set<QString> declared;
        if (const auto propertiesValue{ schemaObject.value(QLatin1String{ KEY_PROPERTIES }) };
            propertiesValue.isObject())
        {
            const auto propertiesObject{ propertiesValue.toObject() };
            for (auto it{ propertiesObject.constBegin() }; it != propertiesObject.constEnd(); ++it)
            {
                declared.insert(it.key());
            }
        }

        std::vector<QRegularExpression> compiledPatterns;
        if (const auto patternPropsValue{ schemaObject.value(QLatin1String{ KEY_PATTERN_PROPERTIES }) };
            patternPropsValue.isObject())
        {
            const auto patternPropsObject{ patternPropsValue.toObject() };
            for (auto it{ patternPropsObject.constBegin() }; it != patternPropsObject.constEnd(); ++it)
            {
                QRegularExpression re{ it.key() };
                if (re.isValid())
                {
                    compiledPatterns.push_back(std::move(re));
                }
            }
        }

        const bool additionalAllowed{ additionalValue.isUndefined() || !additionalValue.isBool() ||
                                      additionalValue.toBool() };
        const bool hasAdditionalSchema{ additionalValue.isObject() };

        const auto documentObject{ document.toObject() };
        for (auto it{ documentObject.constBegin() }; it != documentObject.constEnd(); ++it)
        {
            const auto key{ it.key() };
            if (declared.contains(key))
            {
                continue;
            }

            const bool matchesPattern{ std::any_of(
                compiledPatterns.begin(), compiledPatterns.end(), [&key](const QRegularExpression& re) {
                    return re.match(key).hasMatch();
                }) };
            if (matchesPattern)
            {
                continue;
            }

            if (hasAdditionalSchema)
            {
                validateNode(it.value(), additionalValue, appendSegment(path, key), result, 0);
                continue;
            }

            if (!additionalAllowed || m_strictMode)
            {
                result.addError(
                    appendSegment(path, key),
                    QStringLiteral("Additional property not allowed: %1").arg(key),
                    QLatin1String{ KEY_ADDITIONAL_PROPERTIES },
                    QString{},
                    key);
            }
        }
    }

    void JsonSchemaValidator::validateObject(
        const QJsonValue& document,
        const QJsonValue& schema,
        const QString& path,
        ValidationResult& result,
        std::size_t currentDepth) const
    {
        validateRequired(document, schema, path, result);
        validateProperties(document, schema, path, result, currentDepth);
        validateAdditionalProperties(document, schema, path, result);

        const auto schemaObject{ schema.toObject() };
        const auto documentSize{ sizeOf(document) };

        if (const auto node{ schemaObject.value(QLatin1String{ KEY_MIN_PROPERTIES }) }; node.isDouble())
        {
            const auto minProps{ static_cast<std::size_t>(node.toInt()) };
            if (documentSize < minProps)
            {
                result.addError(
                    path,
                    QStringLiteral("Object has fewer properties than minProperties"),
                    QLatin1String{ KEY_MIN_PROPERTIES },
                    QString::number(minProps),
                    QString::number(documentSize));
            }
        }

        if (const auto node{ schemaObject.value(QLatin1String{ KEY_MAX_PROPERTIES }) }; node.isDouble())
        {
            const auto maxProps{ static_cast<std::size_t>(node.toInt()) };
            if (documentSize > maxProps)
            {
                result.addError(
                    path,
                    QStringLiteral("Object has more properties than maxProperties"),
                    QLatin1String{ KEY_MAX_PROPERTIES },
                    QString::number(maxProps),
                    QString::number(documentSize));
            }
        }

        const auto documentObject{ document.toObject() };

        if (const auto node{ schemaObject.value(QLatin1String{ KEY_DEPENDENT_REQUIRED }) }; node.isObject())
        {
            const auto nodeObject{ node.toObject() };
            for (auto it{ nodeObject.constBegin() }; it != nodeObject.constEnd(); ++it)
            {
                if (!documentObject.contains(it.key()) || !it.value().isArray())
                {
                    continue;
                }
                for (const auto& requiredEntry : it.value().toArray())
                {
                    if (!requiredEntry.isString())
                    {
                        continue;
                    }
                    const auto requiredName{ requiredEntry.toString() };
                    if (!documentObject.contains(requiredName))
                    {
                        result.addError(
                            path,
                            QStringLiteral("Missing dependent required property: %1").arg(requiredName),
                            QLatin1String{ KEY_DEPENDENT_REQUIRED },
                            requiredName,
                            QStringLiteral("missing"));
                    }
                }
            }
        }

        if (const auto node{ schemaObject.value(QLatin1String{ KEY_DEPENDENT_SCHEMAS }) }; node.isObject())
        {
            const auto nodeObject{ node.toObject() };
            for (auto it{ nodeObject.constBegin() }; it != nodeObject.constEnd(); ++it)
            {
                if (documentObject.contains(it.key()))
                {
                    validateNode(document, it.value(), path, result, currentDepth + 1);
                }
            }
        }
    }

    void JsonSchemaValidator::validateArray(
        const QJsonValue& document,
        const QJsonValue& schema,
        const QString& path,
        ValidationResult& result,
        std::size_t currentDepth) const
    {
        const auto documentArray = document.toArray();
        const auto documentSize{ static_cast<std::size_t>(documentArray.size()) };
        const auto schemaObject{ schema.toObject() };

        if (const auto node{ schemaObject.value(QLatin1String{ KEY_MIN_ITEMS }) }; node.isDouble())
        {
            const auto minItems{ static_cast<std::size_t>(node.toInt()) };
            if (documentSize < minItems)
            {
                result.addError(
                    path,
                    QStringLiteral("Array has fewer items than minItems"),
                    QLatin1String{ KEY_MIN_ITEMS },
                    QString::number(minItems),
                    QString::number(documentSize));
            }
        }

        if (const auto node{ schemaObject.value(QLatin1String{ KEY_MAX_ITEMS }) }; node.isDouble())
        {
            const auto maxItems{ static_cast<std::size_t>(node.toInt()) };
            if (documentSize > maxItems)
            {
                result.addError(
                    path,
                    QStringLiteral("Array has more items than maxItems"),
                    QLatin1String{ KEY_MAX_ITEMS },
                    QString::number(maxItems),
                    QString::number(documentSize));
            }
        }

        if (const auto node{ schemaObject.value(QLatin1String{ KEY_UNIQUE_ITEMS }) }; node.isBool() && node.toBool())
        {
            for (std::size_t i{ 0 }; i < documentSize; ++i)
            {
                bool duplicateFound{ false };
                for (std::size_t j{ i + 1 }; j < documentSize; ++j)
                {
                    if (documentArray.at(static_cast<qsizetype>(i)) == documentArray.at(static_cast<qsizetype>(j)))
                    {
                        result.addError(
                            path,
                            QStringLiteral("Array items are not unique"),
                            QLatin1String{ KEY_UNIQUE_ITEMS },
                            QStringLiteral("true"),
                            QStringLiteral("duplicate at indices %1,%2").arg(i).arg(j));
                        duplicateFound = true;
                        break;
                    }
                }
                if (duplicateFound)
                {
                    break;
                }
            }
        }

        std::size_t tupleCount{ 0 };
        QJsonArray tupleSchemaArray;
        bool hasTupleSchema{ false };
        if (const auto prefixValue{ schemaObject.value(QLatin1String{ KEY_PREFIX_ITEMS }) }; prefixValue.isArray())
        {
            tupleSchemaArray = prefixValue.toArray();
            tupleCount = static_cast<std::size_t>(tupleSchemaArray.size());
            hasTupleSchema = true;
        }
        else if (const auto itemsValue{ schemaObject.value(QLatin1String{ KEY_ITEMS }) }; itemsValue.isArray())
        {
            tupleSchemaArray = itemsValue.toArray();
            tupleCount = static_cast<std::size_t>(tupleSchemaArray.size());
            hasTupleSchema = true;
        }

        std::size_t validatedCount{ 0 };
        if (hasTupleSchema)
        {
            for (std::size_t i{ 0 }; i < documentSize && i < tupleCount; ++i)
            {
                validateNode(
                    documentArray.at(static_cast<qsizetype>(i)),
                    tupleSchemaArray.at(static_cast<qsizetype>(i)),
                    appendIndex(path, i),
                    result,
                    currentDepth + 1);
            }
            validatedCount = std::min(documentSize, tupleCount);
        }

        if (const auto itemsValue{ schemaObject.value(QLatin1String{ KEY_ITEMS }) };
            !itemsValue.isUndefined() && !itemsValue.isArray())
        {
            for (std::size_t i{ validatedCount }; i < documentSize; ++i)
            {
                validateNode(
                    documentArray.at(static_cast<qsizetype>(i)),
                    itemsValue,
                    appendIndex(path, i),
                    result,
                    currentDepth + 1);
            }
        }

        if (const auto containsValue{ schemaObject.value(QLatin1String{ KEY_CONTAINS }) }; !containsValue.isUndefined())
        {
            std::size_t matchCount{ 0 };
            for (std::size_t i{ 0 }; i < documentSize; ++i)
            {
                ValidationResult subResult;
                validateNode(
                    documentArray.at(static_cast<qsizetype>(i)),
                    containsValue,
                    appendIndex(path, i),
                    subResult,
                    currentDepth + 1);
                if (subResult.isValid())
                {
                    ++matchCount;
                }
            }

            std::size_t minContains{ 1 };
            if (const auto minNode{ schemaObject.value(QLatin1String{ KEY_MIN_CONTAINS }) }; minNode.isDouble())
            {
                minContains = static_cast<std::size_t>(minNode.toInt());
            }

            if (matchCount < minContains)
            {
                result.addError(
                    path,
                    QStringLiteral("Array does not contain enough matching items"),
                    QLatin1String{ KEY_CONTAINS },
                    QString::number(minContains),
                    QString::number(matchCount));
            }

            if (const auto maxNode{ schemaObject.value(QLatin1String{ KEY_MAX_CONTAINS }) }; maxNode.isDouble())
            {
                const auto maxContains{ static_cast<std::size_t>(maxNode.toInt()) };
                if (matchCount > maxContains)
                {
                    result.addError(
                        path,
                        QStringLiteral("Array contains more matching items than maxContains"),
                        QLatin1String{ KEY_MAX_CONTAINS },
                        QString::number(maxContains),
                        QString::number(matchCount));
                }
            }
        }
    }

    void JsonSchemaValidator::validateAllOf(
        const QJsonValue& document,
        const QJsonValue& schema,
        const QString& path,
        ValidationResult& result,
        std::size_t currentDepth) const
    {
        const auto node{ schema.toObject().value(QLatin1String{ KEY_ALL_OF }) };
        if (!node.isArray())
        {
            return;
        }

        for (const auto& subSchema : node.toArray())
        {
            validateNode(document, subSchema, path, result, currentDepth + 1);
        }
    }

    void JsonSchemaValidator::validateAnyOf(
        const QJsonValue& document,
        const QJsonValue& schema,
        const QString& path,
        ValidationResult& result,
        std::size_t currentDepth) const
    {
        const auto node{ schema.toObject().value(QLatin1String{ KEY_ANY_OF }) };
        if (!node.isArray())
        {
            return;
        }

        for (const auto& subSchema : node.toArray())
        {
            ValidationResult subResult;
            validateNode(document, subSchema, path, subResult, currentDepth + 1);
            if (subResult.isValid())
            {
                return;
            }
        }

        result.addError(path, QStringLiteral("Value does not match any schema in anyOf"), QLatin1String{ KEY_ANY_OF });
    }

    void JsonSchemaValidator::validateOneOf(
        const QJsonValue& document,
        const QJsonValue& schema,
        const QString& path,
        ValidationResult& result,
        std::size_t currentDepth) const
    {
        const auto node{ schema.toObject().value(QLatin1String{ KEY_ONE_OF }) };
        if (!node.isArray())
        {
            return;
        }

        std::size_t matchCount{ 0 };
        for (const auto& subSchema : node.toArray())
        {
            ValidationResult subResult;
            validateNode(document, subSchema, path, subResult, currentDepth + 1);
            if (subResult.isValid())
            {
                ++matchCount;
            }
        }

        if (matchCount != 1)
        {
            result.addError(
                path,
                QStringLiteral("Value must match exactly one schema in oneOf"),
                QLatin1String{ KEY_ONE_OF },
                QStringLiteral("1"),
                QString::number(matchCount));
        }
    }

    void JsonSchemaValidator::validateNot(
        const QJsonValue& document,
        const QJsonValue& schema,
        const QString& path,
        ValidationResult& result,
        std::size_t currentDepth) const
    {
        const auto node{ schema.toObject().value(QLatin1String{ KEY_NOT }) };
        if (node.isUndefined())
        {
            return;
        }

        ValidationResult subResult;
        validateNode(document, node, path, subResult, currentDepth + 1);
        if (subResult.isValid())
        {
            result.addError(path, QStringLiteral("Value must not match schema in 'not'"), QLatin1String{ KEY_NOT });
        }
    }

    void JsonSchemaValidator::validateIfThenElse(
        const QJsonValue& document,
        const QJsonValue& schema,
        const QString& path,
        ValidationResult& result,
        std::size_t currentDepth) const
    {
        const auto schemaObject{ schema.toObject() };
        const auto ifNode{ schemaObject.value(QLatin1String{ KEY_IF }) };
        if (ifNode.isUndefined())
        {
            return;
        }

        ValidationResult ifResult;
        validateNode(document, ifNode, path, ifResult, currentDepth + 1);

        if (ifResult.isValid())
        {
            if (const auto thenNode{ schemaObject.value(QLatin1String{ KEY_THEN }) }; !thenNode.isUndefined())
            {
                validateNode(document, thenNode, path, result, currentDepth + 1);
            }
        }
        else
        {
            if (const auto elseNode{ schemaObject.value(QLatin1String{ KEY_ELSE }) }; !elseNode.isUndefined())
            {
                validateNode(document, elseNode, path, result, currentDepth + 1);
            }
        }
    }

    bool JsonSchemaValidator::referenceExists(const QString& reference) const noexcept
    {
        try
        {
            [[maybe_unused]] const auto resolved{ resolveReference(reference) };
            return true;
        }
        catch (...)
        {
            return false;
        }
    }

    QJsonValue JsonSchemaValidator::resolveReference(const QString& reference) const
    {
        if (const auto it{ m_refCache.find(reference) }; it != m_refCache.end())
        {
            return it->second;
        }

        if (reference.isEmpty() || reference.at(0) != QLatin1Char{ '#' })
        {
            throw std::runtime_error{ "Unsupported external $ref: " + reference.toStdString() };
        }

        QString pointer{ reference.mid(1) };

        if (pointer.isEmpty())
        {
            m_refCache.emplace(reference, m_schema);
            return m_schema;
        }

        if (pointer.at(0) != QLatin1Char{ '/' })
        {
            const auto anchorIt{ m_anchorIndex.find(pointer) };
            if (anchorIt == m_anchorIndex.end())
            {
                throw std::runtime_error{ "Unknown $anchor: " + pointer.toStdString() };
            }
            pointer = anchorIt->second;
        }
        else
        {
            pointer = pointer.mid(1);
        }

        QJsonValue current{ m_schema };
        qsizetype start{ 0 };
        while (start <= pointer.size())
        {
            const qsizetype slash{ pointer.indexOf(QLatin1Char{ '/' }, start) };
            const QString rawSegment{ slash < 0 ? pointer.mid(start) : pointer.mid(start, slash - start) };

            if (!rawSegment.isEmpty())
            {
                QString segment{ rawSegment };
                segment.replace(QStringLiteral("~1"), QStringLiteral("/"));
                segment.replace(QStringLiteral("~0"), QStringLiteral("~"));

                if (current.isObject())
                {
                    const auto currentObject{ current.toObject() };
                    if (!currentObject.contains(segment))
                    {
                        throw std::runtime_error{ "Reference path not found: " + reference.toStdString() };
                    }
                    current = currentObject.value(segment);
                }
                else if (current.isArray())
                {
                    bool ok{ false };
                    const auto index{ segment.toLongLong(&ok) };
                    const auto currentArray = current.toArray();
                    if (!ok || index < 0 || index >= currentArray.size())
                    {
                        throw std::runtime_error{ "Invalid array index in $ref: " + reference.toStdString() };
                    }
                    current = currentArray.at(static_cast<qsizetype>(index));
                }
                else
                {
                    throw std::runtime_error{ "Cannot traverse into scalar for $ref: " + reference.toStdString() };
                }
            }

            if (slash < 0)
            {
                break;
            }
            start = slash + 1;
        }

        m_refCache.emplace(reference, current);
        return current;
    }

    void JsonSchemaValidator::buildAnchorIndex()
    {
        m_anchorIndex.clear();
        if (!m_schema.isObject())
        {
            return;
        }
        scanForAnchors(m_schema, QString{});
    }

    void JsonSchemaValidator::scanForAnchors(const QJsonValue& node, const QString& path)
    {
        if (node.isObject())
        {
            const QJsonObject nodeObject{ node.toObject() };
            const QJsonValue anchorValue{ nodeObject.value(QLatin1String{ KEY_ANCHOR }) };
            if (anchorValue.isString())
            {
                m_anchorIndex.emplace(anchorValue.toString(), path);
            }

            for (auto it{ nodeObject.constBegin() }; it != nodeObject.constEnd(); ++it)
            {
                const QString childPath{ path.isEmpty() ? it.key() : path + QLatin1Char{ '/' } + it.key() };
                const QJsonValue childValue{ it.value() };
                scanForAnchors(childValue, childPath);
            }
        }
        else if (node.isArray())
        {
            const QJsonArray nodeArray = node.toArray();
            for (qsizetype i{ 0 }; i < nodeArray.size(); ++i)
            {
                const QString childPath{ path + QLatin1Char{ '/' } + QString::number(i) };
                const QJsonValue childValue{ nodeArray.at(i) };
                scanForAnchors(childValue, childPath);
            }
        }
    }

    void JsonSchemaValidator::detectDraft()
    {
        m_schemaDraft = SchemaDraft::Unknown;

        if (!m_schema.isObject())
        {
            return;
        }

        const auto schemaUri{ m_schema.toObject().value(QLatin1String{ KEY_SCHEMA }) };
        if (!schemaUri.isString())
        {
            return;
        }

        const auto uri{ schemaUri.toString() };
        if (uri.contains(QStringLiteral("2020-12")))
        {
            m_schemaDraft = SchemaDraft::Draft202012;
        }
        else if (uri.contains(QStringLiteral("2019-09")))
        {
            m_schemaDraft = SchemaDraft::Draft201909;
        }
        else if (uri.contains(QStringLiteral("draft-07")))
        {
            m_schemaDraft = SchemaDraft::Draft07;
        }
        else if (uri.contains(QStringLiteral("draft-06")))
        {
            m_schemaDraft = SchemaDraft::Draft06;
        }
        else if (uri.contains(QStringLiteral("draft-04")))
        {
            m_schemaDraft = SchemaDraft::Draft04;
        }
    }

    QString JsonSchemaValidator::draftToString() const noexcept
    {
        switch (m_schemaDraft)
        {
            case SchemaDraft::Draft04:
                return QStringLiteral("04");
            case SchemaDraft::Draft06:
                return QStringLiteral("06");
            case SchemaDraft::Draft07:
                return QStringLiteral("07");
            case SchemaDraft::Draft201909:
                return QStringLiteral("2019-09");
            case SchemaDraft::Draft202012:
                return QStringLiteral("2020-12");
            case SchemaDraft::Unknown:
            default:
                return {};
        }
    }
} // namespace qvistools::json
