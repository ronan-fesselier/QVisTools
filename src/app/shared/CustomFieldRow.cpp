#include "CustomFieldRow.h"

#include "app/shared/serialization/QJsonSerializableDocument.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLineEdit>
#include <QPushButton>
#include <QStackedWidget>

#include <cmath>

namespace qvistools
{
    namespace
    {
        enum class ValueType
        {
            String = 0,
            Number,
            Boolean,
            Null,
            Json
        };
    } // namespace

    CustomFieldRow::CustomFieldRow(QWidget* parent)
        : QWidget{ parent },
          m_keyEdit{ new QLineEdit{ this } },
          m_typeCombo{ new QComboBox{ this } },
          m_valueStack{ new QStackedWidget{ this } },
          m_stringValueEdit{ new QLineEdit{ this } },
          m_numberValueEdit{ new QLineEdit{ this } },
          m_booleanValueCombo{ new QComboBox{ this } },
          m_jsonValueEdit{ new QLineEdit{ this } },
          m_removeButton{ new QPushButton{ tr("Remove"), this } }
    {
        setupLayout();
        setupConnections();
        updateValueStack();
    }

    bool CustomFieldRow::isEmpty() const
    {
        if (!m_keyEdit->text().isEmpty())
        {
            return false;
        }

        switch (static_cast<ValueType>(m_typeCombo->currentData().toInt()))
        {
            case ValueType::String:
                return m_stringValueEdit->text().isEmpty();
            case ValueType::Number:
                return m_numberValueEdit->text().isEmpty();
            case ValueType::Boolean:
                return false;
            case ValueType::Null:
                return true;
            case ValueType::Json:
                return m_jsonValueEdit->text().isEmpty();
        }

        return true;
    }

    CustomFieldRow::Entry CustomFieldRow::toEntry() const
    {
        using dnv::vista::sdk::transport::serialization::json::FromSerializableDocumentTag;
        using dnv::vista::sdk::transport::serialization::json::SerializableDocument;
        using dnv::vista::sdk::transport::serialization::json::ToSerializableDocumentTag;

        if (isEmpty())
        {
            return { std::nullopt, {} };
        }

        const auto key{ m_keyEdit->text().toStdString() };
        if (key.empty())
        {
            return { std::nullopt, tr("Custom field is missing a key") };
        }

        switch (static_cast<ValueType>(m_typeCombo->currentData().toInt()))
        {
            case ValueType::String:
                return { std::make_pair(key, SerializableDocument{ m_stringValueEdit->text().toStdString() }), {} };

            case ValueType::Number:
            {
                bool ok{ false };
                const double value{ m_numberValueEdit->text().toDouble(&ok) };
                if (!ok || !std::isfinite(value))
                {
                    return {
                        std::nullopt,
                        tr("'%1' is not a valid number for key '%2'").arg(m_numberValueEdit->text(), m_keyEdit->text())
                    };
                }
                return { std::make_pair(key, tag_invoke(ToSerializableDocumentTag{}, QJsonValue{ value })), {} };
            }

            case ValueType::Boolean:
                return { std::make_pair(key, SerializableDocument{ m_booleanValueCombo->currentData().toBool() }), {} };

            case ValueType::Null:
                return { std::make_pair(key, SerializableDocument{}), {} };

            case ValueType::Json:
            {
                QJsonParseError parseError{};
                const auto doc{ QJsonDocument::fromJson(m_jsonValueEdit->text().toUtf8(), &parseError) };
                if (parseError.error != QJsonParseError::NoError)
                {
                    return { std::nullopt,
                             tr("Invalid JSON for key '%1': %2").arg(m_keyEdit->text(), parseError.errorString()) };
                }
                if (!doc.isArray() && !doc.isObject())
                {
                    return { std::nullopt,
                             tr("JSON value for key '%1' must be an object or an array").arg(m_keyEdit->text()) };
                }
                return { std::make_pair(
                             key,
                             tag_invoke(
                                 ToSerializableDocumentTag{},
                                 doc.isArray() ? QJsonValue{ doc.array() } : QJsonValue{ doc.object() })),
                         {} };
            }
        }

        return { std::nullopt, {} };
    }

    void CustomFieldRow::setEntry(
        const std::string& key, const dnv::vista::sdk::transport::serialization::json::SerializableDocument& value)
    {
        using dnv::vista::sdk::transport::serialization::json::FromSerializableDocumentTag;

        m_keyEdit->setText(QString::fromStdString(key));

        switch (value.kind())
        {
            case dnv::vista::sdk::transport::serialization::json::SerializableDocument::Kind::Boolean:
                m_typeCombo->setCurrentIndex(m_typeCombo->findData(static_cast<int>(ValueType::Boolean)));
                m_booleanValueCombo->setCurrentIndex(value.asBoolean() ? 0 : 1);
                break;

            case dnv::vista::sdk::transport::serialization::json::SerializableDocument::Kind::Integer:
                m_typeCombo->setCurrentIndex(m_typeCombo->findData(static_cast<int>(ValueType::Number)));
                m_numberValueEdit->setText(QString::number(value.asInteger()));
                break;

            case dnv::vista::sdk::transport::serialization::json::SerializableDocument::Kind::Double:
                m_typeCombo->setCurrentIndex(m_typeCombo->findData(static_cast<int>(ValueType::Number)));
                m_numberValueEdit->setText(QString::number(value.asDouble()));
                break;

            case dnv::vista::sdk::transport::serialization::json::SerializableDocument::Kind::String:
                m_typeCombo->setCurrentIndex(m_typeCombo->findData(static_cast<int>(ValueType::String)));
                m_stringValueEdit->setText(QString::fromStdString(value.asString()));
                break;

            case dnv::vista::sdk::transport::serialization::json::SerializableDocument::Kind::Null:
                m_typeCombo->setCurrentIndex(m_typeCombo->findData(static_cast<int>(ValueType::Null)));
                break;

            case dnv::vista::sdk::transport::serialization::json::SerializableDocument::Kind::Object:
            case dnv::vista::sdk::transport::serialization::json::SerializableDocument::Kind::Array:
            {
                m_typeCombo->setCurrentIndex(m_typeCombo->findData(static_cast<int>(ValueType::Json)));
                QJsonValue jsonValue;
                tag_invoke(FromSerializableDocumentTag{}, value, jsonValue);
                const auto json{ jsonValue.isArray() ? QJsonDocument{ jsonValue.toArray() }
                                                     : QJsonDocument{ jsonValue.toObject() } };
                m_jsonValueEdit->setText(QString::fromUtf8(json.toJson(QJsonDocument::Compact)));
                break;
            }
        }

        updateValueStack();
    }

    void CustomFieldRow::setupLayout()
    {
        m_keyEdit->setPlaceholderText(tr("Key"));

        m_typeCombo->addItem(tr("Boolean"), static_cast<int>(ValueType::Boolean));
        m_typeCombo->addItem(tr("JSON"), static_cast<int>(ValueType::Json));
        m_typeCombo->addItem(tr("Null"), static_cast<int>(ValueType::Null));
        m_typeCombo->addItem(tr("Number"), static_cast<int>(ValueType::Number));
        m_typeCombo->addItem(tr("String"), static_cast<int>(ValueType::String));
        m_typeCombo->setSizeAdjustPolicy(QComboBox::AdjustToContents);
        m_typeCombo->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);

        m_stringValueEdit->setPlaceholderText(tr("Value"));

        m_numberValueEdit->setPlaceholderText(tr("0"));

        m_booleanValueCombo->addItem(tr("true"), true);
        m_booleanValueCombo->addItem(tr("false"), false);
        m_booleanValueCombo->setSizeAdjustPolicy(QComboBox::AdjustToContents);
        m_booleanValueCombo->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);

        auto* booleanValuePage{ new QWidget{ this } };
        auto* booleanValueLayout{ new QHBoxLayout{ booleanValuePage } };
        booleanValueLayout->setContentsMargins(0, 0, 0, 0);
        booleanValueLayout->addWidget(m_booleanValueCombo);
        booleanValueLayout->addStretch(1);

        m_jsonValueEdit->setPlaceholderText(tr("{...} or [...]"));

        m_valueStack->addWidget(m_stringValueEdit);
        m_valueStack->addWidget(m_numberValueEdit);
        m_valueStack->addWidget(booleanValuePage);
        m_valueStack->addWidget(new QWidget{ this });
        m_valueStack->addWidget(m_jsonValueEdit);

        auto* layout{ new QHBoxLayout{ this } };
        layout->setContentsMargins(0, 0, 0, 0);
        layout->addWidget(m_keyEdit, 1);
        layout->addWidget(m_typeCombo);
        layout->addWidget(m_valueStack, 1);
        layout->addWidget(m_removeButton);
    }

    void CustomFieldRow::setupConnections()
    {
        QObject::connect(m_typeCombo, &QComboBox::currentIndexChanged, this, [this](int) {
            updateValueStack();
            emit changed();
        });

        QObject::connect(m_keyEdit, &QLineEdit::textChanged, this, &CustomFieldRow::changed);
        QObject::connect(m_stringValueEdit, &QLineEdit::textChanged, this, &CustomFieldRow::changed);
        QObject::connect(m_numberValueEdit, &QLineEdit::textChanged, this, &CustomFieldRow::changed);
        QObject::connect(m_booleanValueCombo, &QComboBox::currentIndexChanged, this, [this](int) { emit changed(); });
        QObject::connect(m_jsonValueEdit, &QLineEdit::textChanged, this, &CustomFieldRow::changed);

        QObject::connect(m_removeButton, &QPushButton::clicked, this, &CustomFieldRow::removeRequested);
    }

    void CustomFieldRow::updateValueStack()
    {
        m_valueStack->setCurrentIndex(m_typeCombo->currentData().toInt());
    }
} // namespace qvistools
