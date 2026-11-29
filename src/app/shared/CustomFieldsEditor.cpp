#include "CustomFieldsEditor.h"

#include "CustomFieldRow.h"

#include <QPushButton>
#include <QSet>
#include <QVBoxLayout>

#include <algorithm>

namespace qvistools
{
    CustomFieldsEditor::CustomFieldsEditor(const QString& title, QWidget* parent)
        : QGroupBox{ title, parent },
          m_rowsLayout{ new QVBoxLayout },
          m_addButton{ new QPushButton{ tr("Add field"), this } }
    {
        setCheckable(true);
        setChecked(false);

        auto* layout{ new QVBoxLayout{ this } };
        layout->addLayout(m_rowsLayout);
        layout->addWidget(m_addButton);

        QObject::connect(m_addButton, &QPushButton::clicked, this, &CustomFieldsEditor::addRow);
        QObject::connect(this, &QGroupBox::toggled, this, [this](bool) { emitChanged(); });
    }

    viscore::transport::CustomFields CustomFieldsEditor::customFields() const
    {
        if (!isChecked())
        {
            return std::nullopt;
        }

        auto document{ dnv::vista::sdk::transport::serialization::json::SerializableDocument::object() };
        bool hasAnyEntry{ false };
        QSet<QString> seenKeys;

        for (const auto* row : m_rows)
        {
            const auto entry{ row->toEntry() };
            if (!entry.error.isEmpty())
            {
                return std::nullopt;
            }

            if (!entry.value.has_value())
            {
                continue;
            }

            const auto key{ QString::fromStdString(entry.value->first) };
            if (seenKeys.contains(key))
            {
                return std::nullopt;
            }
            seenKeys.insert(key);

            document.set(entry.value->first, entry.value->second);
            hasAnyEntry = true;
        }

        if (!hasAnyEntry)
        {
            return std::nullopt;
        }

        return document;
    }

    void CustomFieldsEditor::setCustomFields(const viscore::transport::CustomFields& customFields)
    {
        clear();

        if (!customFields.has_value() || !customFields->isObject())
        {
            return;
        }

        setChecked(true);

        for (const auto& [key, value] : customFields->asObject())
        {
            addRow();
            m_rows.back()->setEntry(key, value);
        }

        emitChanged();
    }

    void CustomFieldsEditor::clear()
    {
        for (auto* row : m_rows)
        {
            m_rowsLayout->removeWidget(row);
            row->deleteLater();
        }
        m_rows.clear();

        setChecked(false);
        emitChanged();
    }

    void CustomFieldsEditor::addRow()
    {
        auto* row{ new CustomFieldRow{ this } };
        m_rows.push_back(row);
        m_rowsLayout->addWidget(row);

        QObject::connect(row, &CustomFieldRow::changed, this, [this]() { emitChanged(); });
        QObject::connect(row, &CustomFieldRow::removeRequested, this, [this, row]() { removeRow(row); });

        emitChanged();
    }

    void CustomFieldsEditor::removeRow(CustomFieldRow* row)
    {
        const auto it{ std::find(m_rows.begin(), m_rows.end(), row) };
        if (it == m_rows.end())
        {
            return;
        }

        m_rows.erase(it);
        m_rowsLayout->removeWidget(row);
        row->deleteLater();

        emitChanged();
    }

    void CustomFieldsEditor::emitChanged()
    {
        emit customFieldsChanged();

        QStringList errors;

        if (!isChecked())
        {
            emit errorsChanged(errors);
            return;
        }

        QSet<QString> seenKeys;
        for (const auto* row : m_rows)
        {
            const auto entry{ row->toEntry() };
            if (!entry.error.isEmpty())
            {
                errors << entry.error;
                continue;
            }

            if (!entry.value.has_value())
            {
                continue;
            }

            const auto key{ QString::fromStdString(entry.value->first) };
            if (seenKeys.contains(key))
            {
                errors << tr("Duplicate key '%1' in custom fields").arg(key);
                continue;
            }
            seenKeys.insert(key);
        }
        emit errorsChanged(errors);
    }
} // namespace qvistools
