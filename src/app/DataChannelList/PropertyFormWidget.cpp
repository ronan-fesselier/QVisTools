#include "PropertyFormWidget.h"

#include "app/detail/QStringUtils.h"
#include "app/detail/QWidgetUtils.h"
#include "app/shared/CustomFieldsEditor.h"
#include "DataChannelTypeFieldWidget.h"
#include "FormatFieldWidget.h"
#include "RangeFieldWidget.h"
#include "UnitFieldWidget.h"

#include <viscore/transport/datachannel/Property.h>

#include <QCheckBox>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QSizePolicy>
#include <QVBoxLayout>

namespace qvistools
{
    namespace
    {
        using detail::setFixedWidthToContent;
    } // namespace

    PropertyFormWidget::PropertyFormWidget(QWidget* parent)
        : QGroupBox{ tr("Property"), parent },
          m_dataChannelTypeWidget{ new DataChannelTypeFieldWidget{ this } },
          m_formatWidget{ new FormatFieldWidget{ this } },
          m_rangeWidget{ new RangeFieldWidget{ this } },
          m_unitWidget{ new UnitFieldWidget{ this } },
          m_qualityCodingCheckBox{ new QCheckBox{ this } },
          m_qualityCodingEdit{ new QLineEdit{ this } },
          m_alertPriorityCheckBox{ new QCheckBox{ this } },
          m_alertPriorityEdit{ new QLineEdit{ this } },
          m_nameCheckBox{ new QCheckBox{ this } },
          m_nameEdit{ new QLineEdit{ this } },
          m_remarksCheckBox{ new QCheckBox{ this } },
          m_remarksEdit{ new QLineEdit{ this } },
          m_customPropertiesEditor{ new CustomFieldsEditor{ tr("CustomProperties"), this } }
    {
        setupLayout();
        setupConnections();
        rebuildProperty();
    }

    const std::optional<dnv::vista::sdk::transport::datachannel::Property>& PropertyFormWidget::property()
        const noexcept
    {
        return m_property;
    }

    void PropertyFormWidget::clear()
    {
        m_dataChannelTypeWidget->clear();
        m_formatWidget->clear();
        m_rangeWidget->clear();
        m_unitWidget->clear();

        m_qualityCodingCheckBox->setChecked(false);
        m_qualityCodingEdit->clear();
        m_alertPriorityCheckBox->setChecked(false);
        m_alertPriorityEdit->clear();
        m_nameCheckBox->setChecked(false);
        m_nameEdit->clear();
        m_remarksCheckBox->setChecked(false);
        m_remarksEdit->clear();

        m_customPropertiesEditor->clear();

        rebuildProperty();
    }

    void PropertyFormWidget::setProperty(const dnv::vista::sdk::transport::datachannel::Property& property)
    {
        m_dataChannelTypeWidget->setDataChannelType(property.dataChannelType());
        m_formatWidget->setFormat(property.format());

        if (property.range().has_value())
        {
            m_rangeWidget->setRange(*property.range());
        }
        else
        {
            m_rangeWidget->clear();
        }

        if (property.unit().has_value())
        {
            m_unitWidget->setUnit(*property.unit());
        }
        else
        {
            m_unitWidget->clear();
        }

        m_qualityCodingCheckBox->setChecked(property.qualityCoding().has_value());
        m_qualityCodingEdit->setEnabled(property.qualityCoding().has_value());
        m_qualityCodingEdit->setText(
            property.qualityCoding().has_value() ? detail::toQString(*property.qualityCoding()) : QString{});

        m_alertPriorityCheckBox->setChecked(property.alertPriority().has_value());
        m_alertPriorityEdit->setEnabled(property.alertPriority().has_value());
        m_alertPriorityEdit->setText(
            property.alertPriority().has_value() ? detail::toQString(*property.alertPriority()) : QString{});

        m_nameCheckBox->setChecked(property.name().has_value());
        m_nameEdit->setEnabled(property.name().has_value());
        m_nameEdit->setText(property.name().has_value() ? detail::toQString(*property.name()) : QString{});

        m_remarksCheckBox->setChecked(property.remarks().has_value());
        m_remarksEdit->setEnabled(property.remarks().has_value());
        m_remarksEdit->setText(property.remarks().has_value() ? detail::toQString(*property.remarks()) : QString{});

        m_customPropertiesEditor->setCustomFields(property.customProperties());

        rebuildProperty();
    }

    void PropertyFormWidget::setupLayout()
    {
        auto* layout{ new QVBoxLayout{ this } };
        layout->addWidget(m_dataChannelTypeWidget);
        layout->addWidget(m_formatWidget);
        layout->addWidget(m_rangeWidget);
        layout->addWidget(m_unitWidget);
        layout->addWidget(setupOptionalFieldsGroup());
        layout->addWidget(m_customPropertiesEditor);
    }

    void PropertyFormWidget::setupConnections()
    {
        QObject::connect(
            m_dataChannelTypeWidget,
            &DataChannelTypeFieldWidget::errorsChanged,
            this,
            [this](const QStringList& errors) { setSubWidgetErrors(QStringLiteral("dataChannelType"), errors); });
        QObject::connect(m_formatWidget, &FormatFieldWidget::errorsChanged, this, [this](const QStringList& errors) {
            setSubWidgetErrors(QStringLiteral("format"), errors);
        });
        QObject::connect(m_rangeWidget, &RangeFieldWidget::errorsChanged, this, [this](const QStringList& errors) {
            setSubWidgetErrors(QStringLiteral("range"), errors);
        });
        QObject::connect(m_unitWidget, &UnitFieldWidget::errorsChanged, this, [this](const QStringList& errors) {
            setSubWidgetErrors(QStringLiteral("unit"), errors);
        });

        const auto connectOptionalField{ [this](QCheckBox* checkBox, QLineEdit* edit) {
            QObject::connect(checkBox, &QCheckBox::toggled, this, [this, edit](bool checked) {
                edit->setEnabled(checked);
                rebuildProperty();
            });
            QObject::connect(edit, &QLineEdit::textChanged, this, [this](const QString&) { rebuildProperty(); });
        } };

        connectOptionalField(m_qualityCodingCheckBox, m_qualityCodingEdit);
        connectOptionalField(m_alertPriorityCheckBox, m_alertPriorityEdit);
        connectOptionalField(m_nameCheckBox, m_nameEdit);
        connectOptionalField(m_remarksCheckBox, m_remarksEdit);

        QObject::connect(
            m_customPropertiesEditor, &CustomFieldsEditor::errorsChanged, this, [this](const QStringList& errors) {
                setSubWidgetErrors(QStringLiteral("customProperties"), errors);
            });
    }

    void PropertyFormWidget::rebuildProperty()
    {
        QStringList subWidgetErrors;
        for (const auto& errors : m_subWidgetErrorsBySource)
        {
            subWidgetErrors << errors;
        }

        if (!m_dataChannelTypeWidget->dataChannelType().has_value() || !m_formatWidget->format().has_value())
        {
            m_property = std::nullopt;
            emit propertyChanged(m_property);
            emit errorsChanged(subWidgetErrors);
            return;
        }

        viscore::datachannel::PropertyFields fields{ .dataChannelType = *m_dataChannelTypeWidget->dataChannelType(),
                                                     .format = *m_formatWidget->format(),
                                                     .range = m_rangeWidget->range(),
                                                     .unit = m_unitWidget->unit(),
                                                     .qualityCoding = std::nullopt,
                                                     .alertPriority = std::nullopt,
                                                     .name = std::nullopt,
                                                     .remarks = std::nullopt,
                                                     .customProperties = m_customPropertiesEditor->customFields() };

        if (m_qualityCodingCheckBox->isChecked())
        {
            fields.qualityCoding = m_qualityCodingEdit->text().toStdString();
        }
        if (m_alertPriorityCheckBox->isChecked())
        {
            fields.alertPriority = m_alertPriorityEdit->text().toStdString();
        }
        if (m_nameCheckBox->isChecked())
        {
            fields.name = m_nameEdit->text().toStdString();
        }
        if (m_remarksCheckBox->isChecked())
        {
            fields.remarks = m_remarksEdit->text().toStdString();
        }

        const auto result{ viscore::datachannel::buildProperty(fields) };

        m_property = subWidgetErrors.isEmpty() ? result.property : std::nullopt;
        emit propertyChanged(m_property);

        QStringList lines{ subWidgetErrors };
        for (const auto& error : result.errors)
        {
            lines << detail::toQString(error.message);
        }
        emit errorsChanged(lines);
    }

    void PropertyFormWidget::setSubWidgetErrors(const QString& source, const QStringList& errors)
    {
        m_subWidgetErrorsBySource[source] = errors;
        rebuildProperty();
    }

    QGroupBox* PropertyFormWidget::setupOptionalFieldsGroup()
    {
        auto* box{ new QGroupBox{ tr("Additional fields"), this } };

        const auto& widthReference{ QStringLiteral("000000000000000000") };

        m_qualityCodingEdit->setEnabled(false);
        m_qualityCodingEdit->setToolTip(tr("QualityCoding (ISO 19848 Table 16)"));
        setFixedWidthToContent(m_qualityCodingEdit, widthReference);

        m_alertPriorityEdit->setEnabled(false);
        m_alertPriorityEdit->setToolTip(
            tr("AlertPriority (ISO 19848 Table 16), required when the Data Channel Type is Alert"));
        setFixedWidthToContent(m_alertPriorityEdit, widthReference);

        m_nameEdit->setEnabled(false);
        m_nameEdit->setToolTip(tr("Name (ISO 19848 Table 16)"));
        setFixedWidthToContent(m_nameEdit, widthReference);

        m_remarksEdit->setEnabled(false);
        m_remarksEdit->setToolTip(tr("Remarks (ISO 19848 Table 16)"));
        setFixedWidthToContent(m_remarksEdit, widthReference);

        auto* grid{ new QGridLayout{ box } };
        grid->addWidget(new QLabel{ tr("QualityCoding") }, 0, 0);
        grid->addWidget(m_qualityCodingCheckBox, 0, 1);
        grid->addWidget(m_qualityCodingEdit, 0, 2);

        grid->addWidget(new QLabel{ tr("AlertPriority") }, 1, 0);
        grid->addWidget(m_alertPriorityCheckBox, 1, 1);
        grid->addWidget(m_alertPriorityEdit, 1, 2);

        grid->addWidget(new QLabel{ tr("Name") }, 2, 0);
        grid->addWidget(m_nameCheckBox, 2, 1);
        grid->addWidget(m_nameEdit, 2, 2);

        grid->addWidget(new QLabel{ tr("Remarks") }, 3, 0);
        grid->addWidget(m_remarksCheckBox, 3, 1);
        grid->addWidget(m_remarksEdit, 3, 2);

        grid->setColumnStretch(3, 1);

        return box;
    }
} // namespace qvistools
