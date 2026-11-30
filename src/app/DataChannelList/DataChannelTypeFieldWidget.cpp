#include "DataChannelTypeFieldWidget.h"

#include "app/detail/QStringUtils.h"
#include "app/detail/QWidgetUtils.h"

#include <viscore/transport/datachannel/DataChannelType.h>

#include <dnv/vista/sdk/transport/ISO19848.h>

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLineEdit>

#include <algorithm>
#include <limits>

namespace qvistools
{
    namespace
    {
        using detail::setFixedWidthToContent;
    } // namespace

    DataChannelTypeFieldWidget::DataChannelTypeFieldWidget(QWidget* parent)
        : QGroupBox{ tr("DataChannelType"), parent },
          m_typeCombo{ new QComboBox{ this } },
          m_updateCycleCheckBox{ new QCheckBox{ this } },
          m_updateCycleEdit{ new QLineEdit{ this } },
          m_calculationPeriodCheckBox{ new QCheckBox{ this } },
          m_calculationPeriodEdit{ new QLineEdit{ this } }
    {
        setupLayout();
        setupConnections();
        rebuildDataChannelType();
    }

    const std::optional<dnv::vista::sdk::transport::datachannel::DataChannelType>& DataChannelTypeFieldWidget::
        dataChannelType() const noexcept
    {
        return m_dataChannelType;
    }

    void DataChannelTypeFieldWidget::clear()
    {
        m_typeCombo->setCurrentIndex(0);
        m_updateCycleCheckBox->setChecked(false);
        m_updateCycleEdit->clear();
        m_calculationPeriodCheckBox->setChecked(false);
        m_calculationPeriodEdit->clear();
        rebuildDataChannelType();
    }

    void DataChannelTypeFieldWidget::setDataChannelType(
        const dnv::vista::sdk::transport::datachannel::DataChannelType& dataChannelType)
    {
        const auto index{ m_typeCombo->findData(detail::toQString(dataChannelType.type())) };
        m_typeCombo->setCurrentIndex(index >= 0 ? index : 0);

        m_updateCycleCheckBox->setChecked(dataChannelType.updateCycle().has_value());
        m_updateCycleEdit->setEnabled(dataChannelType.updateCycle().has_value());
        m_updateCycleEdit->setText(
            dataChannelType.updateCycle().has_value() ? QString::number(*dataChannelType.updateCycle()) : QString{});

        m_calculationPeriodCheckBox->setChecked(dataChannelType.calculationPeriod().has_value());
        m_calculationPeriodEdit->setEnabled(dataChannelType.calculationPeriod().has_value());
        m_calculationPeriodEdit->setText(
            dataChannelType.calculationPeriod().has_value() ? QString::number(*dataChannelType.calculationPeriod())
                                                            : QString{});
        rebuildDataChannelType();
    }

    void DataChannelTypeFieldWidget::setupLayout()
    {
        auto& iso{ dnv::vista::sdk::transport::ISO19848::instance() };
        const auto& dataChannelTypeNames{ iso.dataChannelTypeNames(iso.latest()) };
        std::vector<dnv::vista::sdk::transport::DataChannelTypeName> typeNames{ dataChannelTypeNames.begin(),
                                                                                dataChannelTypeNames.end() };
        std::ranges::sort(typeNames, [](const auto& lhs, const auto& rhs) { return lhs.type < rhs.type; });
        for (const auto& typeName : typeNames)
        {
            m_typeCombo->addItem(detail::toQString(typeName.type), detail::toQString(typeName.type));
            m_typeCombo->setItemData(
                m_typeCombo->count() - 1, detail::toQString(typeName.description), Qt::ToolTipRole);
        }
        m_typeCombo->setToolTip(tr("Type (ISO 19848 Table 17)"));
        m_typeCombo->setSizeAdjustPolicy(QComboBox::AdjustToContents);
        m_typeCombo->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);

        m_updateCycleCheckBox->setToolTip(tr("UpdateCycle (ISO 19848 Table 17)"));
        m_updateCycleEdit->setPlaceholderText(tr("Seconds"));
        m_updateCycleEdit->setEnabled(false);
        setFixedWidthToContent(m_updateCycleEdit, QStringLiteral("000000.000"));

        m_calculationPeriodCheckBox->setToolTip(tr("CalculationPeriod (ISO 19848 Table 17)"));
        m_calculationPeriodEdit->setPlaceholderText(tr("Seconds"));
        m_calculationPeriodEdit->setEnabled(false);
        setFixedWidthToContent(m_calculationPeriodEdit, QStringLiteral("000000.000"));

        auto* form{ new QFormLayout{ this } };
        form->addRow(tr("Type"), m_typeCombo);

        auto* updateCycleRow{ new QHBoxLayout };
        updateCycleRow->addWidget(m_updateCycleCheckBox);
        updateCycleRow->addWidget(m_updateCycleEdit);
        updateCycleRow->addStretch(1);
        form->addRow(tr("UpdateCycle"), updateCycleRow);

        auto* calculationPeriodRow{ new QHBoxLayout };
        calculationPeriodRow->addWidget(m_calculationPeriodCheckBox);
        calculationPeriodRow->addWidget(m_calculationPeriodEdit);
        calculationPeriodRow->addStretch(1);
        form->addRow(tr("CalculationPeriod"), calculationPeriodRow);
    }

    void DataChannelTypeFieldWidget::setupConnections()
    {
        QObject::connect(m_typeCombo, &QComboBox::currentIndexChanged, this, [this](int) { rebuildDataChannelType(); });

        QObject::connect(m_updateCycleCheckBox, &QCheckBox::toggled, this, [this](bool checked) {
            m_updateCycleEdit->setEnabled(checked);
            rebuildDataChannelType();
        });
        QObject::connect(
            m_updateCycleEdit, &QLineEdit::textChanged, this, [this](const QString&) { rebuildDataChannelType(); });

        QObject::connect(m_calculationPeriodCheckBox, &QCheckBox::toggled, this, [this](bool checked) {
            m_calculationPeriodEdit->setEnabled(checked);
            rebuildDataChannelType();
        });
        QObject::connect(m_calculationPeriodEdit, &QLineEdit::textChanged, this, [this](const QString&) {
            rebuildDataChannelType();
        });
    }

    void DataChannelTypeFieldWidget::rebuildDataChannelType()
    {
        viscore::datachannel::DataChannelTypeFields fields{ .type = m_typeCombo->currentData().toString().toStdString(),
                                                            .updateCycle = std::nullopt,
                                                            .calculationPeriod = std::nullopt };

        if (m_updateCycleCheckBox->isChecked())
        {
            bool ok{ false };
            fields.updateCycle = m_updateCycleEdit->text().toDouble(&ok);
            if (!ok)
            {
                fields.updateCycle = std::numeric_limits<double>::quiet_NaN();
            }
        }

        if (m_calculationPeriodCheckBox->isChecked())
        {
            bool ok{ false };
            fields.calculationPeriod = m_calculationPeriodEdit->text().toDouble(&ok);
            if (!ok)
            {
                fields.calculationPeriod = std::numeric_limits<double>::quiet_NaN();
            }
        }

        const auto result{ viscore::datachannel::buildDataChannelType(fields) };

        m_dataChannelType = result.dataChannelType;
        emit dataChannelTypeChanged(m_dataChannelType);

        QStringList lines;
        for (const auto& error : result.errors)
        {
            lines << detail::toQString(error.message);
        }
        emit errorsChanged(lines);
    }
} // namespace qvistools
