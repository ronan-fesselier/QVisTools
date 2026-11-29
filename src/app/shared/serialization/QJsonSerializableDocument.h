#pragma once

#include <dnv/vista/sdk/transport/serialization/json/SerializableDocument.h>

#include <QJsonValue>

dnv::vista::sdk::transport::serialization::json::SerializableDocument tag_invoke(
    dnv::vista::sdk::transport::serialization::json::ToSerializableDocumentTag, const QJsonValue& value);

void tag_invoke(
    dnv::vista::sdk::transport::serialization::json::FromSerializableDocumentTag,
    const dnv::vista::sdk::transport::serialization::json::SerializableDocument& doc,
    QJsonValue& out);
