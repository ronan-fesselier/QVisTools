#pragma once

#include <viscore/transport/serialization/CustomFields.h>

#include <QGroupBox>
#include <QStringList>

#include <vector>

class QPushButton;
class QVBoxLayout;

namespace qvistools
{
    class CustomFieldRow;

    class CustomFieldsEditor final : public QGroupBox
    {
        Q_OBJECT

    public:
        explicit CustomFieldsEditor(const QString& title, QWidget* parent = nullptr);

        [[nodiscard]] viscore::transport::CustomFields customFields() const;

        void setCustomFields(const viscore::transport::CustomFields& customFields);

        void clear();

    private:
        void addRow();
        void removeRow(CustomFieldRow* row);
        void emitChanged();

        QVBoxLayout* m_rowsLayout;
        QPushButton* m_addButton;
        std::vector<CustomFieldRow*> m_rows;

    signals:
        void customFieldsChanged();
        void errorsChanged(const QStringList& errors);
    };
} // namespace qvistools
