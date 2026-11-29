#include <app/shared/serialization/QJsonSerializableDocument.h>

#include <QJsonArray>
#include <QJsonObject>

#include <doctest/doctest.h>

#include <limits>

using dnv::vista::sdk::transport::serialization::json::FromSerializableDocumentTag;
using dnv::vista::sdk::transport::serialization::json::SerializableDocument;
using dnv::vista::sdk::transport::serialization::json::ToSerializableDocumentTag;

TEST_SUITE("QJsonSerializableDocument")
{
    TEST_CASE("QJsonValue::Double beyond int64 range stays Double")
    {
        const QJsonValue huge{ 1e20 };
        const auto doc{ tag_invoke(ToSerializableDocumentTag{}, huge) };
        CHECK(doc.kind() == SerializableDocument::Kind::Double);
    }

    TEST_CASE("QJsonValue::Double whole number in range becomes Integer")
    {
        const QJsonValue whole{ 42.0 };
        const auto doc{ tag_invoke(ToSerializableDocumentTag{}, whole) };
        CHECK(doc.kind() == SerializableDocument::Kind::Integer);
        CHECK(doc.asInteger() == 42);
    }

    TEST_CASE("QJsonValue::Double at INT64_MIN boundary becomes Integer")
    {
        const QJsonValue min{ -9223372036854775808.0 };
        const auto doc{ tag_invoke(ToSerializableDocumentTag{}, min) };
        CHECK(doc.kind() == SerializableDocument::Kind::Integer);
        CHECK(doc.asInteger() == std::numeric_limits<std::int64_t>::min());
    }

    TEST_CASE("QJsonValue::Double at INT64_MAX boundary stays Double")
    {
        const QJsonValue atBoundary{ 9223372036854775808.0 };
        const auto doc{ tag_invoke(ToSerializableDocumentTag{}, atBoundary) };
        CHECK(doc.kind() == SerializableDocument::Kind::Double);
    }

    TEST_CASE("QJsonValue::Double fractional stays Double")
    {
        const QJsonValue frac{ 3.14 };
        const auto doc{ tag_invoke(ToSerializableDocumentTag{}, frac) };
        CHECK(doc.kind() == SerializableDocument::Kind::Double);
    }

    TEST_CASE("QJsonValue::Double non-finite values stay Double")
    {
        const QJsonValue inf{ std::numeric_limits<double>::infinity() };
        const auto infDoc{ tag_invoke(ToSerializableDocumentTag{}, inf) };
        CHECK(infDoc.kind() == SerializableDocument::Kind::Double);

        const QJsonValue nan{ std::numeric_limits<double>::quiet_NaN() };
        const auto nanDoc{ tag_invoke(ToSerializableDocumentTag{}, nan) };
        CHECK(nanDoc.kind() == SerializableDocument::Kind::Double);
    }

    TEST_CASE("QJsonValue round-trip preserves primitive types")
    {
        const QJsonObject object{ { "name", QStringLiteral("value") },
                                  { "count", 42 },
                                  { "ratio", 3.14 },
                                  { "enabled", true },
                                  { "nothing", QJsonValue{} } };
        const QJsonValue original{ object };

        const auto doc{ tag_invoke(ToSerializableDocumentTag{}, original) };
        QJsonValue roundTripped;
        tag_invoke(FromSerializableDocumentTag{}, doc, roundTripped);

        CHECK(roundTripped.toObject().value("name").toString() == QStringLiteral("value"));
        CHECK(roundTripped.toObject().value("count").toInt() == 42);
        CHECK(roundTripped.toObject().value("ratio").toDouble() == doctest::Approx(3.14));
        CHECK(roundTripped.toObject().value("enabled").toBool() == true);
        CHECK(roundTripped.toObject().value("nothing").isNull());
    }

    TEST_CASE("QJsonValue round-trip preserves nested arrays")
    {
        const QJsonArray array{ 1, 2, 3 };
        const QJsonValue original{ array };

        const auto doc{ tag_invoke(ToSerializableDocumentTag{}, original) };
        CHECK(doc.kind() == SerializableDocument::Kind::Array);
        CHECK(doc.asArray().size() == 3);

        QJsonValue roundTripped;
        tag_invoke(FromSerializableDocumentTag{}, doc, roundTripped);

        REQUIRE(roundTripped.isArray());
        const QJsonArray roundTrippedArray = roundTripped.toArray();
        REQUIRE(roundTrippedArray.size() == 3);
        CHECK(roundTrippedArray[0].toInt() == 1);
        CHECK(roundTrippedArray[1].toInt() == 2);
        CHECK(roundTrippedArray[2].toInt() == 3);
    }
}
