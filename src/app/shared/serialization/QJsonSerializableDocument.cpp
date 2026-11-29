#include "QJsonSerializableDocument.h"

#include <QJsonArray>
#include <QJsonObject>

#include <cmath>
#include <cstdint>
#include <limits>

dnv::vista::sdk::transport::serialization::json::SerializableDocument tag_invoke(
    dnv::vista::sdk::transport::serialization::json::ToSerializableDocumentTag, const QJsonValue& value)
{
    using dnv::vista::sdk::transport::serialization::json::SerializableDocument;

    switch (value.type())
    {
        case QJsonValue::Null:
        case QJsonValue::Undefined:
            return SerializableDocument{};
        case QJsonValue::Bool:
            return SerializableDocument{ value.toBool() };
        case QJsonValue::Double:
        {
            const double d{ value.toDouble() };
            constexpr double INT64_MIN_AS_DOUBLE{ static_cast<double>(std::numeric_limits<std::int64_t>::min()) };
            constexpr double INT64_MAX_PLUS_ONE{ -INT64_MIN_AS_DOUBLE };
            if (std::isfinite(d) && std::trunc(d) == d && d >= INT64_MIN_AS_DOUBLE && d < INT64_MAX_PLUS_ONE)
            {
                return SerializableDocument{ static_cast<std::int64_t>(d) };
            }
            return SerializableDocument{ d };
        }
        case QJsonValue::String:
            return SerializableDocument{ value.toString().toStdString() };
        case QJsonValue::Array:
        {
            SerializableDocument::Array array;
            for (const auto& element : value.toArray())
            {
                array.push_back(
                    tag_invoke(dnv::vista::sdk::transport::serialization::json::ToSerializableDocumentTag{}, element));
            }
            return SerializableDocument{ std::move(array) };
        }
        case QJsonValue::Object:
        {
            SerializableDocument::Object object;
            const auto jsonObject{ value.toObject() };
            for (auto it{ jsonObject.constBegin() }; it != jsonObject.constEnd(); ++it)
            {
                object.emplace_back(
                    it.key().toStdString(),
                    tag_invoke(
                        dnv::vista::sdk::transport::serialization::json::ToSerializableDocumentTag{}, it.value()));
            }
            return SerializableDocument{ std::move(object) };
        }
    }

    return SerializableDocument{};
}

void tag_invoke(
    dnv::vista::sdk::transport::serialization::json::FromSerializableDocumentTag,
    const dnv::vista::sdk::transport::serialization::json::SerializableDocument& doc,
    QJsonValue& out)
{
    using dnv::vista::sdk::transport::serialization::json::SerializableDocument;

    switch (doc.kind())
    {
        case SerializableDocument::Kind::Null:
            out = QJsonValue{};
            break;
        case SerializableDocument::Kind::Boolean:
            out = QJsonValue{ doc.asBoolean() };
            break;
        case SerializableDocument::Kind::Integer:
            out = QJsonValue{ static_cast<qint64>(doc.asInteger()) };
            break;
        case SerializableDocument::Kind::Double:
            out = QJsonValue{ doc.asDouble() };
            break;
        case SerializableDocument::Kind::String:
            out = QJsonValue{ QString::fromStdString(doc.asString()) };
            break;
        case SerializableDocument::Kind::Array:
        {
            QJsonArray array;
            for (const auto& element : doc.asArray())
            {
                QJsonValue elementValue;
                tag_invoke(
                    dnv::vista::sdk::transport::serialization::json::FromSerializableDocumentTag{},
                    element,
                    elementValue);
                array.append(elementValue);
            }
            out = array;
            break;
        }
        case SerializableDocument::Kind::Object:
        {
            QJsonObject object;
            for (const auto& [key, element] : doc.asObject())
            {
                QJsonValue elementValue;
                tag_invoke(
                    dnv::vista::sdk::transport::serialization::json::FromSerializableDocumentTag{},
                    element,
                    elementValue);
                object.insert(QString::fromStdString(key), elementValue);
            }
            out = object;
            break;
        }
    }
}
