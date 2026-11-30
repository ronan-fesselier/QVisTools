#include "UnitFieldWidget.h"

#include "app/detail/QStringUtils.h"
#include "app/detail/QWidgetUtils.h"
#include "app/shared/CustomFieldsEditor.h"

#include <viscore/transport/datachannel/Unit.h>

#include <QFormLayout>
#include <QLineEdit>
#include <QSizePolicy>
#include <QVBoxLayout>

namespace qvistools
{
    namespace
    {
        using detail::setFixedWidthToContent;
    } // namespace

    UnitFieldWidget::UnitFieldWidget(QWidget* parent)
        : QGroupBox{ tr("Unit"), parent },
          m_unitSymbolEdit{ new QLineEdit{ this } },
          m_quantityNameEdit{ new QLineEdit{ this } },
          m_customElementsEditor{ new CustomFieldsEditor{ tr("CustomElements"), this } }
    {
        setupLayout();
        setupConnections();
        rebuildUnit();
    }

    const std::optional<dnv::vista::sdk::transport::datachannel::Unit>& UnitFieldWidget::unit() const noexcept
    {
        return m_unit;
    }

    void UnitFieldWidget::clear()
    {
        setChecked(false);
        m_unitSymbolEdit->clear();
        m_quantityNameEdit->clear();
        m_customElementsEditor->clear();
        rebuildUnit();
    }

    void UnitFieldWidget::setUnit(const dnv::vista::sdk::transport::datachannel::Unit& unit)
    {
        setChecked(true);
        m_unitSymbolEdit->setText(detail::toQString(unit.unitSymbol()));
        m_quantityNameEdit->setText(
            unit.quantityName().has_value() ? detail::toQString(*unit.quantityName()) : QString{});
        m_customElementsEditor->setCustomFields(unit.customElements());
        rebuildUnit();
    }

    void UnitFieldWidget::setupLayout()
    {
        setCheckable(true);
        setChecked(false);
        setToolTip(tr("Unit (ISO 19848 Table 21), required when the Data Channel Type is Decimal"));

        m_unitSymbolEdit->setPlaceholderText(tr("e.g. degC"));
        m_unitSymbolEdit->setToolTip(tr("UnitSymbol (ISO 19848 Table 21)"));
        setFixedWidthToContent(m_unitSymbolEdit, QStringLiteral("000000000000"));

        m_quantityNameEdit->setPlaceholderText(tr("e.g. Temperature"));
        m_quantityNameEdit->setToolTip(tr("QuantityName (ISO 19848 Table 21)"));
        setFixedWidthToContent(m_quantityNameEdit, QStringLiteral("000000000000"));

        auto* form{ new QFormLayout };
        form->addRow(tr("UnitSymbol"), m_unitSymbolEdit);
        form->addRow(tr("QuantityName"), m_quantityNameEdit);

        auto* layout{ new QVBoxLayout{ this } };
        layout->addLayout(form);
        layout->addWidget(m_customElementsEditor);
    }

    void UnitFieldWidget::setupConnections()
    {
        QObject::connect(this, &QGroupBox::toggled, this, [this](bool) { rebuildUnit(); });
        QObject::connect(m_unitSymbolEdit, &QLineEdit::textChanged, this, [this](const QString&) { rebuildUnit(); });
        QObject::connect(m_quantityNameEdit, &QLineEdit::textChanged, this, [this](const QString&) { rebuildUnit(); });
        QObject::connect(
            m_customElementsEditor, &CustomFieldsEditor::errorsChanged, this, [this](const QStringList& errors) {
                m_customElementsErrors = errors;
                rebuildUnit();
            });
    }

    void UnitFieldWidget::rebuildUnit()
    {
        if (!isChecked())
        {
            m_unit = std::nullopt;
            emit unitChanged(m_unit);
            emit errorsChanged({});
            return;
        }

        const viscore::datachannel::UnitFields fields{ .unitSymbol = m_unitSymbolEdit->text().toStdString(),
                                                       .quantityName = m_quantityNameEdit->text().toStdString(),
                                                       .customElements = m_customElementsEditor->customFields() };

        const auto result{ viscore::datachannel::buildUnit(fields) };

        m_unit = m_customElementsErrors.isEmpty() ? result.unit : std::nullopt;
        emit unitChanged(m_unit);

        QStringList lines;
        for (const auto& error : result.errors)
        {
            lines << detail::toQString(error.message);
        }
        lines << m_customElementsErrors;
        emit errorsChanged(lines);
    }
} // namespace qvistools
