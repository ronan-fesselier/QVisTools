#pragma once

#include <dnv/vista/sdk/core/CodebookName.h>

#include <QWidget>

#include <string>
#include <vector>

class QComboBox;
class QLabel;
class QLineEdit;

namespace qvistools
{
    class MetadataTagRow final : public QWidget
    {
        Q_OBJECT

    public:
        MetadataTagRow(
            dnv::vista::sdk::CodebookName name,
            const std::vector<std::string>& standardValues,
            QWidget* parent = nullptr);

        [[nodiscard]] dnv::vista::sdk::CodebookName codebookName() const noexcept { return m_name; }
        [[nodiscard]] QString value() const;
        [[nodiscard]] bool isCustomValue() const;

        void setValue(const QString& value);
        void setValueFieldMinimumWidth(int width);
        void setPrefixLabelFixedWidth(int width);

    private:
        void updateCustomValueStyle();

        dnv::vista::sdk::CodebookName m_name;
        QLabel* m_prefixLabel;
        QComboBox* m_valueCombo;
        QLineEdit* m_valueEdit;
        std::vector<std::string> m_standardValues;

    signals:
        void valueChanged(dnv::vista::sdk::CodebookName name, const QString& value);
    };
} // namespace qvistools
