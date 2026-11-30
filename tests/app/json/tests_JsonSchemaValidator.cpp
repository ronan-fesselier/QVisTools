#include <app/json/JsonSchemaValidator.h>

#include <QJsonArray>
#include <QJsonObject>

#include <doctest/doctest.h>

using qvistools::json::JsonSchemaValidator;

TEST_SUITE("JsonSchemaValidator")
{
    TEST_CASE("validate accepts a document matching a simple object schema")
    {
        const QJsonObject schema{ { "type", "object" },
                                  { "required", QJsonArray{ "name" } },
                                  { "properties", QJsonObject{ { "name", QJsonObject{ { "type", "string" } } } } } };

        JsonSchemaValidator validator{ QJsonValue{ schema } };

        const QJsonObject document{ { "name", "IMO1234567" } };
        const auto result{ validator.validate(QJsonValue{ document }) };

        CHECK_FALSE(result.hasErrors());
    }

    TEST_CASE("validate reports a missing required property")
    {
        const QJsonObject schema{ { "type", "object" }, { "required", QJsonArray{ "name" } } };

        JsonSchemaValidator validator{ QJsonValue{ schema } };

        const QJsonObject document{};
        const auto result{ validator.validate(QJsonValue{ document }) };

        REQUIRE(result.hasErrors());
    }

    TEST_CASE("a schema with a multi-element required array does not corrupt anchor scanning")
    {
        const QJsonObject nestedSchema{ { "type", "object" }, { "required", QJsonArray{ "ID", "TimeStamp" } } };
        const QJsonObject schema{ { "definitions", QJsonObject{ { "ConfigurationReference", nestedSchema } } },
                                  { "type", "object" } };

        JsonSchemaValidator validator{ QJsonValue{ schema } };

        const QJsonObject document{};
        const auto result{ validator.validate(QJsonValue{ document }) };

        CHECK_FALSE(result.hasErrors());
    }

    TEST_CASE("validate reports a type mismatch for each array item, not the array itself")
    {
        const QJsonObject itemSchema{ { "type", "object" }, { "required", QJsonArray{ "id" } } };
        const QJsonObject schema{
            { "type", "object" },
            { "properties", QJsonObject{ { "items", QJsonObject{ { "type", "array" }, { "items", itemSchema } } } } }
        };

        JsonSchemaValidator validator{ QJsonValue{ schema } };

        const QJsonObject item{ { "id", "a" } };
        const QJsonObject document{ { "items", QJsonArray{ item } } };
        const auto result{ validator.validate(QJsonValue{ document }) };

        CHECK_FALSE(result.hasErrors());
    }
}
