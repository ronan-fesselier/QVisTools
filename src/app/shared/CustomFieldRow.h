#pragma once

#include <dnv/vista/sdk/transport/serialization/json/SerializableDocument.h>

#include <QString>
#include <QWidget>

#include <optional>
#include <string>
#include <utility>

class QComboBox;
class QLineEdit;
class QPushButton;
class QStackedWidget;

namespace qvistools
{
    class CustomFieldRow final : public QWidget
    {
        Q_OBJECT

    public:
        explicit CustomFieldRow(QWidget* parent = nullptr);

        struct Entry
        {
            std::optional<std::pair<std::string, dnv::vista::sdk::transport::serialization::json::SerializableDocument>>
                value;
            QString error;
        };

        [[nodiscard]] bool isEmpty() const;
        [[nodiscard]] Entry toEntry() const;

        void setEntry(
            const std::string& key, const dnv::vista::sdk::transport::serialization::json::SerializableDocument& value);

    private:
        void setupLayout();
        void setupConnections();
        void updateValueStack();

        QLineEdit* m_keyEdit;
        QComboBox* m_typeCombo;
        QStackedWidget* m_valueStack;
        QLineEdit* m_stringValueEdit;
        QLineEdit* m_numberValueEdit;
        QComboBox* m_booleanValueCombo;
        QLineEdit* m_jsonValueEdit;
        QPushButton* m_removeButton;

    signals:
        void changed();
        void removeRequested();
    };
} // namespace qvistools
