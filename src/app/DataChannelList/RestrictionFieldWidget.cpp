#include "RestrictionFieldWidget.h"

#include "app/detail/QStringUtils.h"

#include <viscore/transport/datachannel/Restriction.h>

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QVBoxLayout>

#include <algorithm>
#include <limits>

namespace qvistools
{
    using dnv::vista::sdk::transport::datachannel::Restriction;

    RestrictionFieldWidget::RestrictionFieldWidget(QWidget* parent)
        : QGroupBox{ tr("Restriction"), parent },
          m_minInclusiveCheckBox{ new QCheckBox{ this } },
          m_minInclusiveEdit{ new QLineEdit{ this } },
          m_maxInclusiveCheckBox{ new QCheckBox{ this } },
          m_maxInclusiveEdit{ new QLineEdit{ this } },
          m_minExclusiveCheckBox{ new QCheckBox{ this } },
          m_minExclusiveEdit{ new QLineEdit{ this } },
          m_maxExclusiveCheckBox{ new QCheckBox{ this } },
          m_maxExclusiveEdit{ new QLineEdit{ this } },
          m_lengthCheckBox{ new QCheckBox{ this } },
          m_lengthEdit{ new QLineEdit{ this } },
          m_minLengthCheckBox{ new QCheckBox{ this } },
          m_minLengthEdit{ new QLineEdit{ this } },
          m_maxLengthCheckBox{ new QCheckBox{ this } },
          m_maxLengthEdit{ new QLineEdit{ this } },
          m_fractionDigitsCheckBox{ new QCheckBox{ this } },
          m_fractionDigitsEdit{ new QLineEdit{ this } },
          m_totalDigitsCheckBox{ new QCheckBox{ this } },
          m_totalDigitsEdit{ new QLineEdit{ this } },
          m_patternCheckBox{ new QCheckBox{ this } },
          m_patternEdit{ new QLineEdit{ this } },
          m_whiteSpaceCheckBox{ new QCheckBox{ this } },
          m_whiteSpaceCombo{ new QComboBox{ this } },
          m_enumerationCheckBox{ new QCheckBox{ this } },
          m_enumerationEdit{ new QPlainTextEdit{ this } }
    {
        setupLayout();
        setupConnections();
        rebuildRestriction();
    }

    const std::optional<Restriction>& RestrictionFieldWidget::restriction() const noexcept
    {
        return m_restriction;
    }

    void RestrictionFieldWidget::clear()
    {
        setChecked(false);

        for (auto* checkBox : { m_minInclusiveCheckBox,
                                m_maxInclusiveCheckBox,
                                m_minExclusiveCheckBox,
                                m_maxExclusiveCheckBox,
                                m_lengthCheckBox,
                                m_minLengthCheckBox,
                                m_maxLengthCheckBox,
                                m_fractionDigitsCheckBox,
                                m_totalDigitsCheckBox,
                                m_patternCheckBox,
                                m_whiteSpaceCheckBox,
                                m_enumerationCheckBox })
        {
            checkBox->setChecked(false);
        }

        for (auto* edit : { m_minInclusiveEdit,
                            m_maxInclusiveEdit,
                            m_minExclusiveEdit,
                            m_maxExclusiveEdit,
                            m_lengthEdit,
                            m_minLengthEdit,
                            m_maxLengthEdit,
                            m_fractionDigitsEdit,
                            m_totalDigitsEdit,
                            m_patternEdit })
        {
            edit->clear();
        }

        m_whiteSpaceCombo->setCurrentIndex(0);
        m_enumerationEdit->clear();
        rebuildRestriction();
    }

    void RestrictionFieldWidget::setRestriction(const Restriction& restriction)
    {
        clear();

        const auto setOptionalDouble{ [](QCheckBox* checkBox, QLineEdit* edit, const std::optional<double>& value) {
            if (value.has_value())
            {
                checkBox->setChecked(true);
                edit->setEnabled(true);
                edit->setText(QString::number(*value));
            }
        } };
        const auto setOptionalUInt{
            [](QCheckBox* checkBox, QLineEdit* edit, const std::optional<std::uint32_t>& value) {
                if (value.has_value())
                {
                    checkBox->setChecked(true);
                    edit->setEnabled(true);
                    edit->setText(QString::number(*value));
                }
            }
        };

        setOptionalDouble(m_minInclusiveCheckBox, m_minInclusiveEdit, restriction.minInclusive());
        setOptionalDouble(m_maxInclusiveCheckBox, m_maxInclusiveEdit, restriction.maxInclusive());
        setOptionalDouble(m_minExclusiveCheckBox, m_minExclusiveEdit, restriction.minExclusive());
        setOptionalDouble(m_maxExclusiveCheckBox, m_maxExclusiveEdit, restriction.maxExclusive());

        setOptionalUInt(m_lengthCheckBox, m_lengthEdit, restriction.length());
        setOptionalUInt(m_minLengthCheckBox, m_minLengthEdit, restriction.minLength());
        setOptionalUInt(m_maxLengthCheckBox, m_maxLengthEdit, restriction.maxLength());

        setOptionalUInt(m_fractionDigitsCheckBox, m_fractionDigitsEdit, restriction.fractionDigits());
        setOptionalUInt(m_totalDigitsCheckBox, m_totalDigitsEdit, restriction.totalDigits());

        if (restriction.pattern().has_value())
        {
            m_patternCheckBox->setChecked(true);
            m_patternEdit->setEnabled(true);
            m_patternEdit->setText(detail::toQString(*restriction.pattern()));
        }

        if (restriction.whiteSpace().has_value())
        {
            m_whiteSpaceCheckBox->setChecked(true);
            m_whiteSpaceCombo->setEnabled(true);
            const auto index{ m_whiteSpaceCombo->findData(static_cast<int>(*restriction.whiteSpace())) };
            m_whiteSpaceCombo->setCurrentIndex(index >= 0 ? index : 0);
        }

        if (restriction.enumeration().has_value())
        {
            m_enumerationCheckBox->setChecked(true);
            m_enumerationEdit->setEnabled(true);
            QStringList lines;
            for (const auto& value : *restriction.enumeration())
            {
                lines << detail::toQString(value);
            }
            m_enumerationEdit->setPlainText(lines.join(QStringLiteral("\n")));
        }

        setChecked(true);
        rebuildRestriction();
    }

    namespace
    {
        void addOptionalRow(QFormLayout* form, const QString& label, QCheckBox* checkBox, QWidget* field)
        {
            auto* row{ new QHBoxLayout };
            row->addWidget(checkBox);
            row->addWidget(field);
            row->addStretch(1);
            form->addRow(label, row);
        }
    } // namespace

    QGroupBox* RestrictionFieldWidget::setupNumericBoundsGroup()
    {
        auto* box{ new QGroupBox{ tr("Numeric bounds"), this } };
        auto* form{ new QFormLayout{ box } };

        m_minInclusiveEdit->setEnabled(false);
        m_minInclusiveEdit->setPlaceholderText(tr("MinInclusive"));
        addOptionalRow(form, tr("MinInclusive"), m_minInclusiveCheckBox, m_minInclusiveEdit);

        m_maxInclusiveEdit->setEnabled(false);
        m_maxInclusiveEdit->setPlaceholderText(tr("MaxInclusive"));
        addOptionalRow(form, tr("MaxInclusive"), m_maxInclusiveCheckBox, m_maxInclusiveEdit);

        m_minExclusiveEdit->setEnabled(false);
        m_minExclusiveEdit->setPlaceholderText(tr("MinExclusive"));
        addOptionalRow(form, tr("MinExclusive"), m_minExclusiveCheckBox, m_minExclusiveEdit);

        m_maxExclusiveEdit->setEnabled(false);
        m_maxExclusiveEdit->setPlaceholderText(tr("MaxExclusive"));
        addOptionalRow(form, tr("MaxExclusive"), m_maxExclusiveCheckBox, m_maxExclusiveEdit);

        return box;
    }

    QGroupBox* RestrictionFieldWidget::setupLengthGroup()
    {
        auto* box{ new QGroupBox{ tr("Length constraints"), this } };
        auto* form{ new QFormLayout{ box } };

        m_lengthEdit->setEnabled(false);
        m_lengthEdit->setPlaceholderText(tr("Exact length"));
        addOptionalRow(form, tr("Length"), m_lengthCheckBox, m_lengthEdit);

        m_minLengthEdit->setEnabled(false);
        m_minLengthEdit->setPlaceholderText(tr("Minimum length"));
        addOptionalRow(form, tr("MinLength"), m_minLengthCheckBox, m_minLengthEdit);

        m_maxLengthEdit->setEnabled(false);
        m_maxLengthEdit->setPlaceholderText(tr("Maximum length"));
        addOptionalRow(form, tr("MaxLength"), m_maxLengthCheckBox, m_maxLengthEdit);

        return box;
    }

    QGroupBox* RestrictionFieldWidget::setupDigitsGroup()
    {
        auto* box{ new QGroupBox{ tr("Digits"), this } };
        auto* form{ new QFormLayout{ box } };

        m_fractionDigitsEdit->setEnabled(false);
        m_fractionDigitsEdit->setPlaceholderText(tr("Max decimal places"));
        addOptionalRow(form, tr("FractionDigits"), m_fractionDigitsCheckBox, m_fractionDigitsEdit);

        m_totalDigitsEdit->setEnabled(false);
        m_totalDigitsEdit->setPlaceholderText(tr("Max total digits"));
        addOptionalRow(form, tr("TotalDigits"), m_totalDigitsCheckBox, m_totalDigitsEdit);

        return box;
    }

    QGroupBox* RestrictionFieldWidget::setupOtherGroup()
    {
        auto* box{ new QGroupBox{ tr("Pattern, whitespace and enumeration"), this } };
        auto* form{ new QFormLayout{ box } };

        m_patternEdit->setEnabled(false);
        m_patternEdit->setPlaceholderText(tr("Regex pattern"));
        addOptionalRow(form, tr("Pattern"), m_patternCheckBox, m_patternEdit);

        std::vector<std::pair<QString, int>> whiteSpaceItems{
            { tr("Preserve"), static_cast<int>(Restriction::WhiteSpace::Preserve) },
            { tr("Replace"), static_cast<int>(Restriction::WhiteSpace::Replace) },
            { tr("Collapse"), static_cast<int>(Restriction::WhiteSpace::Collapse) }
        };
        std::ranges::sort(whiteSpaceItems, [](const auto& lhs, const auto& rhs) { return lhs.first < rhs.first; });
        for (const auto& [label, value] : whiteSpaceItems)
        {
            m_whiteSpaceCombo->addItem(label, value);
        }
        m_whiteSpaceCombo->setEnabled(false);
        m_whiteSpaceCombo->setSizeAdjustPolicy(QComboBox::AdjustToContents);
        m_whiteSpaceCombo->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);
        addOptionalRow(form, tr("WhiteSpace"), m_whiteSpaceCheckBox, m_whiteSpaceCombo);

        m_enumerationEdit->setEnabled(false);
        m_enumerationEdit->setPlaceholderText(tr("One value per line"));
        m_enumerationEdit->setMaximumHeight(80);
        addOptionalRow(form, tr("Enumeration"), m_enumerationCheckBox, m_enumerationEdit);

        return box;
    }

    void RestrictionFieldWidget::setupLayout()
    {
        setCheckable(true);
        setChecked(false);
        setToolTip(tr("Restriction (ISO 19848 Table 19)"));

        auto* layout{ new QVBoxLayout{ this } };
        layout->addWidget(setupNumericBoundsGroup());
        layout->addWidget(setupLengthGroup());
        layout->addWidget(setupDigitsGroup());
        layout->addWidget(setupOtherGroup());
    }

    void RestrictionFieldWidget::setupConnections()
    {
        QObject::connect(this, &QGroupBox::toggled, this, [this](bool) { rebuildRestriction(); });

        const auto connectCheckBox{ [this](QCheckBox* checkBox, QWidget* field) {
            QObject::connect(checkBox, &QCheckBox::toggled, this, [this, field](bool checked) {
                field->setEnabled(checked);
                rebuildRestriction();
            });
        } };

        connectCheckBox(m_minInclusiveCheckBox, m_minInclusiveEdit);
        connectCheckBox(m_maxInclusiveCheckBox, m_maxInclusiveEdit);
        connectCheckBox(m_minExclusiveCheckBox, m_minExclusiveEdit);
        connectCheckBox(m_maxExclusiveCheckBox, m_maxExclusiveEdit);
        connectCheckBox(m_lengthCheckBox, m_lengthEdit);
        connectCheckBox(m_minLengthCheckBox, m_minLengthEdit);
        connectCheckBox(m_maxLengthCheckBox, m_maxLengthEdit);
        connectCheckBox(m_fractionDigitsCheckBox, m_fractionDigitsEdit);
        connectCheckBox(m_totalDigitsCheckBox, m_totalDigitsEdit);
        connectCheckBox(m_patternCheckBox, m_patternEdit);
        connectCheckBox(m_whiteSpaceCheckBox, m_whiteSpaceCombo);
        connectCheckBox(m_enumerationCheckBox, m_enumerationEdit);

        for (auto* edit : { m_minInclusiveEdit,
                            m_maxInclusiveEdit,
                            m_minExclusiveEdit,
                            m_maxExclusiveEdit,
                            m_lengthEdit,
                            m_minLengthEdit,
                            m_maxLengthEdit,
                            m_fractionDigitsEdit,
                            m_totalDigitsEdit,
                            m_patternEdit })
        {
            QObject::connect(edit, &QLineEdit::textChanged, this, [this](const QString&) { rebuildRestriction(); });
        }

        QObject::connect(
            m_whiteSpaceCombo, &QComboBox::currentIndexChanged, this, [this](int) { rebuildRestriction(); });
        QObject::connect(m_enumerationEdit, &QPlainTextEdit::textChanged, this, [this]() { rebuildRestriction(); });
    }

    void RestrictionFieldWidget::rebuildRestriction()
    {
        if (!isChecked())
        {
            m_restriction = std::nullopt;
            emit restrictionChanged(m_restriction);
            emit errorsChanged({});
            return;
        }

        viscore::datachannel::RestrictionFields fields{};

        if (m_minInclusiveCheckBox->isChecked())
        {
            bool ok{ false };
            fields.minInclusive = m_minInclusiveEdit->text().toDouble(&ok);
            if (!ok)
            {
                fields.minInclusive = std::numeric_limits<double>::quiet_NaN();
            }
        }
        if (m_maxInclusiveCheckBox->isChecked())
        {
            bool ok{ false };
            fields.maxInclusive = m_maxInclusiveEdit->text().toDouble(&ok);
            if (!ok)
            {
                fields.maxInclusive = std::numeric_limits<double>::quiet_NaN();
            }
        }
        if (m_minExclusiveCheckBox->isChecked())
        {
            bool ok{ false };
            fields.minExclusive = m_minExclusiveEdit->text().toDouble(&ok);
            if (!ok)
            {
                fields.minExclusive = std::numeric_limits<double>::quiet_NaN();
            }
        }
        if (m_maxExclusiveCheckBox->isChecked())
        {
            bool ok{ false };
            fields.maxExclusive = m_maxExclusiveEdit->text().toDouble(&ok);
            if (!ok)
            {
                fields.maxExclusive = std::numeric_limits<double>::quiet_NaN();
            }
        }

        if (m_lengthCheckBox->isChecked())
        {
            fields.length = m_lengthEdit->text().toUInt();
        }
        if (m_minLengthCheckBox->isChecked())
        {
            fields.minLength = m_minLengthEdit->text().toUInt();
        }
        if (m_maxLengthCheckBox->isChecked())
        {
            fields.maxLength = m_maxLengthEdit->text().toUInt();
        }

        if (m_fractionDigitsCheckBox->isChecked())
        {
            fields.fractionDigits = m_fractionDigitsEdit->text().toUInt();
        }
        if (m_totalDigitsCheckBox->isChecked())
        {
            fields.totalDigits = m_totalDigitsEdit->text().toUInt();
        }

        if (m_patternCheckBox->isChecked())
        {
            fields.pattern = m_patternEdit->text().toStdString();
        }
        if (m_whiteSpaceCheckBox->isChecked())
        {
            fields.whiteSpace = m_whiteSpaceCombo->currentText().toStdString();
        }
        if (m_enumerationCheckBox->isChecked())
        {
            std::vector<std::string> values;
            for (const auto& line : m_enumerationEdit->toPlainText().split(QStringLiteral("\n")))
            {
                if (!line.trimmed().isEmpty())
                {
                    values.push_back(line.trimmed().toStdString());
                }
            }
            fields.enumeration = std::move(values);
        }

        const auto result{ viscore::datachannel::buildRestriction(fields) };

        m_restriction = result.restriction;
        emit restrictionChanged(m_restriction);

        QStringList lines;
        for (const auto& error : result.errors)
        {
            lines << detail::toQString(error.message);
        }
        emit errorsChanged(lines);
    }
} // namespace qvistools
