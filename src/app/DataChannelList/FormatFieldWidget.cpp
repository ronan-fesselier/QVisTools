#include "FormatFieldWidget.h"

#include "app/detail/QStringUtils.h"
#include "RestrictionFieldWidget.h"

#include <viscore/transport/datachannel/Format.h>

#include <dnv/vista/sdk/transport/ISO19848.h>

#include <QComboBox>
#include <QFormLayout>
#include <QVBoxLayout>

#include <algorithm>

namespace qvistools
{
    FormatFieldWidget::FormatFieldWidget(QWidget* parent)
        : QGroupBox{ tr("Format"), parent },
          m_typeCombo{ new QComboBox{ this } },
          m_restrictionWidget{ new RestrictionFieldWidget{ this } }
    {
        setupLayout();
        setupConnections();
        rebuildFormat();
    }

    const std::optional<dnv::vista::sdk::transport::datachannel::Format>& FormatFieldWidget::format() const noexcept
    {
        return m_format;
    }

    void FormatFieldWidget::clear()
    {
        m_typeCombo->setCurrentIndex(0);
        m_restrictionWidget->clear();
        rebuildFormat();
    }

    void FormatFieldWidget::setFormat(const dnv::vista::sdk::transport::datachannel::Format& format)
    {
        const auto index{ m_typeCombo->findData(detail::toQString(format.type())) };
        m_typeCombo->setCurrentIndex(index >= 0 ? index : 0);

        if (format.restriction().has_value())
        {
            m_restrictionWidget->setRestriction(*format.restriction());
        }
        else
        {
            m_restrictionWidget->clear();
        }

        rebuildFormat();
    }

    void FormatFieldWidget::setupLayout()
    {
        auto& iso{ dnv::vista::sdk::transport::ISO19848::instance() };
        const auto& formatDataTypes{ iso.formatDataTypes(iso.latest()) };
        std::vector<dnv::vista::sdk::transport::FormatDataType> typeNames{ formatDataTypes.begin(),
                                                                           formatDataTypes.end() };
        std::ranges::sort(typeNames, [](const auto& lhs, const auto& rhs) { return lhs.type < rhs.type; });
        for (const auto& typeName : typeNames)
        {
            m_typeCombo->addItem(detail::toQString(typeName.type), detail::toQString(typeName.type));
            m_typeCombo->setItemData(
                m_typeCombo->count() - 1, detail::toQString(typeName.description), Qt::ToolTipRole);
        }
        m_typeCombo->setToolTip(tr("Type (ISO 19848 Table 18)"));
        m_typeCombo->setSizeAdjustPolicy(QComboBox::AdjustToContents);
        m_typeCombo->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);

        auto* form{ new QFormLayout };
        form->addRow(tr("Type"), m_typeCombo);

        auto* layout{ new QVBoxLayout{ this } };
        layout->addLayout(form);
        layout->addWidget(m_restrictionWidget);
    }

    void FormatFieldWidget::setupConnections()
    {
        QObject::connect(m_typeCombo, &QComboBox::currentIndexChanged, this, [this](int) { rebuildFormat(); });
        QObject::connect(
            m_restrictionWidget, &RestrictionFieldWidget::errorsChanged, this, [this](const QStringList& errors) {
                m_restrictionErrors = errors;
                rebuildFormat();
            });
    }

    void FormatFieldWidget::rebuildFormat()
    {
        const viscore::datachannel::FormatFields fields{ .type = m_typeCombo->currentData().toString().toStdString(),
                                                         .restriction = m_restrictionWidget->restriction() };

        const auto result{ viscore::datachannel::buildFormat(fields) };

        m_format = m_restrictionErrors.isEmpty() ? result.format : std::nullopt;
        emit formatChanged(m_format);

        QStringList lines;
        for (const auto& error : result.errors)
        {
            lines << detail::toQString(error.message);
        }
        lines << m_restrictionErrors;
        emit errorsChanged(lines);
    }
} // namespace qvistools
