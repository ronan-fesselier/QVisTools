#pragma once

#include <QJsonValue>
#include <QString>

#include <cstddef>
#include <unordered_map>
#include <vector>

namespace qvistools::json
{
    class ValidationError final
    {
    public:
        struct ErrorEntry
        {
            QString path;
            QString message;
            QString constraint;
            QString expectedValue = {};
            QString actualValue = {};
        };

        explicit ValidationError(const ErrorEntry& entry);

        ValidationError(
            QString path, QString message, QString constraint, QString expectedValue = {}, QString actualValue = {});

        [[nodiscard]] const QString& path() const noexcept { return m_error.path; }
        [[nodiscard]] const QString& message() const noexcept { return m_error.message; }
        [[nodiscard]] const QString& constraint() const noexcept { return m_error.constraint; }
        [[nodiscard]] const QString& expectedValue() const noexcept { return m_error.expectedValue; }
        [[nodiscard]] const QString& actualValue() const noexcept { return m_error.actualValue; }

        [[nodiscard]] QString toString() const;

    private:
        ErrorEntry m_error;
    };

    class ValidationResult final
    {
    public:
        ValidationResult() = default;
        explicit ValidationResult(std::vector<ValidationError> errors);

        [[nodiscard]] bool isValid() const noexcept { return m_errors.empty(); }
        [[nodiscard]] bool hasErrors() const noexcept { return !m_errors.empty(); }
        [[nodiscard]] std::size_t errorCount() const noexcept { return m_errors.size(); }
        [[nodiscard]] const std::vector<ValidationError>& errors() const noexcept { return m_errors; }
        [[nodiscard]] const ValidationError& error(std::size_t index) const;

        [[nodiscard]] QString errorSummary() const;

        void addError(const ValidationError::ErrorEntry& entry);
        void addError(const ValidationError& error);
        void addError(
            const QString& path,
            const QString& message,
            const QString& constraint,
            const QString& expectedValue = {},
            const QString& actualValue = {});

    private:
        std::vector<ValidationError> m_errors;
    };

    enum class SchemaDraft
    {
        Unknown,
        Draft04,
        Draft06,
        Draft07,
        Draft201909,
        Draft202012
    };

    class JsonSchemaValidator final
    {
    public:
        struct Options
        {
            bool strictMode = false;
            std::size_t maxDepth = 64;
        };

        JsonSchemaValidator() = default;
        explicit JsonSchemaValidator(const QJsonValue& schema);
        JsonSchemaValidator(const QJsonValue& schema, const Options& options);

        bool load(const QJsonValue& schema);
        bool load(const QString& schemaJson);

        [[nodiscard]] bool hasSchema() const noexcept { return m_schemaLoaded; }
        void clear();

        [[nodiscard]] QJsonValue schema() const { return m_schema; }

        [[nodiscard]] ValidationResult validate(const QJsonValue& document) const;

        [[nodiscard]] QString version() const;
        [[nodiscard]] SchemaDraft draft() const noexcept
        {
            return m_schemaLoaded ? m_schemaDraft : SchemaDraft::Unknown;
        }
        [[nodiscard]] QString draftString() const;
        [[nodiscard]] QString title() const;
        [[nodiscard]] QString description() const;

    private:
        void validateNode(
            const QJsonValue& document,
            const QJsonValue& schema,
            const QString& path,
            ValidationResult& result,
            std::size_t currentDepth = 0) const;

        void validateType(
            const QJsonValue& document, const QJsonValue& schema, const QString& path, ValidationResult& result) const;
        void validateRequired(
            const QJsonValue& document, const QJsonValue& schema, const QString& path, ValidationResult& result) const;
        void validateProperties(
            const QJsonValue& document,
            const QJsonValue& schema,
            const QString& path,
            ValidationResult& result,
            std::size_t currentDepth = 0) const;
        void validateNumericConstraints(
            const QJsonValue& document, const QJsonValue& schema, const QString& path, ValidationResult& result) const;
        void validateStringConstraints(
            const QJsonValue& document, const QJsonValue& schema, const QString& path, ValidationResult& result) const;
        void validateEnum(
            const QJsonValue& document, const QJsonValue& schema, const QString& path, ValidationResult& result) const;
        void validateConst(
            const QJsonValue& document, const QJsonValue& schema, const QString& path, ValidationResult& result) const;
        void validateAdditionalProperties(
            const QJsonValue& document, const QJsonValue& schema, const QString& path, ValidationResult& result) const;
        void validateObject(
            const QJsonValue& document,
            const QJsonValue& schema,
            const QString& path,
            ValidationResult& result,
            std::size_t currentDepth = 0) const;
        void validateArray(
            const QJsonValue& document,
            const QJsonValue& schema,
            const QString& path,
            ValidationResult& result,
            std::size_t currentDepth = 0) const;
        void validateAllOf(
            const QJsonValue& document,
            const QJsonValue& schema,
            const QString& path,
            ValidationResult& result,
            std::size_t currentDepth = 0) const;
        void validateAnyOf(
            const QJsonValue& document,
            const QJsonValue& schema,
            const QString& path,
            ValidationResult& result,
            std::size_t currentDepth = 0) const;
        void validateOneOf(
            const QJsonValue& document,
            const QJsonValue& schema,
            const QString& path,
            ValidationResult& result,
            std::size_t currentDepth = 0) const;
        void validateNot(
            const QJsonValue& document,
            const QJsonValue& schema,
            const QString& path,
            ValidationResult& result,
            std::size_t currentDepth = 0) const;
        void validateIfThenElse(
            const QJsonValue& document,
            const QJsonValue& schema,
            const QString& path,
            ValidationResult& result,
            std::size_t currentDepth = 0) const;

        [[nodiscard]] bool referenceExists(const QString& reference) const noexcept;
        [[nodiscard]] QJsonValue resolveReference(const QString& reference) const;
        void buildAnchorIndex();
        void scanForAnchors(const QJsonValue& node, const QString& path);
        void detectDraft();
        [[nodiscard]] QString draftToString() const noexcept;

        static constexpr std::size_t DEFAULT_MAX_DEPTH{ 64 };

        QJsonValue m_schema;
        bool m_schemaLoaded{ false };
        bool m_strictMode{ false };
        std::size_t m_maxDepth{ DEFAULT_MAX_DEPTH };
        SchemaDraft m_schemaDraft{ SchemaDraft::Unknown };
        mutable std::unordered_map<QString, QJsonValue> m_refCache;
        std::unordered_map<QString, QString> m_anchorIndex;
    };
} // namespace qvistools::json
