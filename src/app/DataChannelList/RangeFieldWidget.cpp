#include "RangeFieldWidget.h"

#include "app/detail/QStringUtils.h"
#include "app/detail/QWidgetUtils.h"

#include <viscore/transport/datachannel/Range.h>

#include <QFormLayout>
#include <QLineEdit>
#include <QSizePolicy>

#include <limits>

namespace qvistools
{
    namespace
    {
        using detail::setFixedWidthToContent;
    } // namespace

    RangeFieldWidget::RangeFieldWidget(QWidget* parent)
        : QGroupBox{ tr("Range"), parent },
          m_lowEdit{ new QLineEdit{ this } },
          m_highEdit{ new QLineEdit{ this } }
    {
        setupLayout();
        setupConnections();
        rebuildRange();
    }

    const std::optional<dnv::vista::sdk::transport::datachannel::Range>& RangeFieldWidget::range() const noexcept
    {
        return m_range;
    }

    void RangeFieldWidget::clear()
    {
        setChecked(false);
        m_lowEdit->clear();
        m_highEdit->clear();
        rebuildRange();
    }

    void RangeFieldWidget::setRange(const dnv::vista::sdk::transport::datachannel::Range& range)
    {
        setChecked(true);
        m_lowEdit->setText(QString::number(range.low()));
        m_highEdit->setText(QString::number(range.high()));
        rebuildRange();
    }

    void RangeFieldWidget::setupLayout()
    {
        setCheckable(true);
        setChecked(false);
        setToolTip(tr("Range (ISO 19848 Table 20), required when the Data Channel Type is Decimal"));

        m_lowEdit->setPlaceholderText(tr("Lower limit"));
        setFixedWidthToContent(m_lowEdit, QStringLiteral("-000000000.000"));

        m_highEdit->setPlaceholderText(tr("Upper limit"));
        setFixedWidthToContent(m_highEdit, QStringLiteral("-000000000.000"));

        auto* form{ new QFormLayout{ this } };
        form->addRow(tr("Low"), m_lowEdit);
        form->addRow(tr("High"), m_highEdit);
    }

    void RangeFieldWidget::setupConnections()
    {
        QObject::connect(this, &QGroupBox::toggled, this, [this](bool) { rebuildRange(); });
        QObject::connect(m_lowEdit, &QLineEdit::textChanged, this, [this](const QString&) { rebuildRange(); });
        QObject::connect(m_highEdit, &QLineEdit::textChanged, this, [this](const QString&) { rebuildRange(); });
    }

    void RangeFieldWidget::rebuildRange()
    {
        if (!isChecked())
        {
            m_range = std::nullopt;
            emit rangeChanged(m_range);
            emit errorsChanged({});
            return;
        }

        bool lowOk{ false };
        const double low{ m_lowEdit->text().toDouble(&lowOk) };

        bool highOk{ false };
        const double high{ m_highEdit->text().toDouble(&highOk) };

        const viscore::datachannel::RangeFields fields{ .low = lowOk ? low : std::numeric_limits<double>::quiet_NaN(),
                                                        .high =
                                                            highOk ? high : std::numeric_limits<double>::quiet_NaN() };

        const auto result{ viscore::datachannel::buildRange(fields) };

        m_range = result.range;
        emit rangeChanged(m_range);

        QStringList lines;
        for (const auto& error : result.errors)
        {
            lines << detail::toQString(error.message);
        }
        emit errorsChanged(lines);
    }
} // namespace qvistools
