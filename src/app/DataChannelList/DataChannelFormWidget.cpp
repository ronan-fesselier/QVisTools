#include "DataChannelFormWidget.h"

#include "app/detail/QStringUtils.h"
#include "DataChannelIdFormWidget.h"
#include "PropertyFormWidget.h"

#include <viscore/transport/datachannel/DataChannel.h>

#include <QVBoxLayout>

namespace qvistools
{
    DataChannelFormWidget::DataChannelFormWidget(QWidget* parent)
        : QGroupBox{ tr("Data Channel"), parent },
          m_dataChannelIdFormWidget{ new DataChannelIdFormWidget{ this } },
          m_propertyFormWidget{ new PropertyFormWidget{ this } }
    {
        setupLayout();
        setupConnections();
        rebuildDataChannel();
    }

    const std::optional<dnv::vista::sdk::transport::datachannel::DataChannel>& DataChannelFormWidget::dataChannel()
        const noexcept
    {
        return m_dataChannel;
    }

    void DataChannelFormWidget::clear()
    {
        m_dataChannelIdFormWidget->clear();
        m_propertyFormWidget->clear();
    }

    void DataChannelFormWidget::setDataChannel(const dnv::vista::sdk::transport::datachannel::DataChannel& dataChannel)
    {
        m_dataChannelIdFormWidget->setDataChannelId(dataChannel.dataChannelId());
        m_propertyFormWidget->setProperty(dataChannel.property());
    }

    DataChannelIdFormWidget* DataChannelFormWidget::dataChannelIdFormWidget() const noexcept
    {
        return m_dataChannelIdFormWidget;
    }

    void DataChannelFormWidget::setupLayout()
    {
        auto* layout{ new QVBoxLayout{ this } };
        layout->addWidget(m_dataChannelIdFormWidget);
        layout->addWidget(m_propertyFormWidget);
    }

    void DataChannelFormWidget::setupConnections()
    {
        QObject::connect(
            m_dataChannelIdFormWidget,
            &DataChannelIdFormWidget::errorsChanged,
            this,
            [this](const QStringList& errors) { setSubWidgetErrors(QStringLiteral("dataChannelId"), errors); });
        QObject::connect(
            m_propertyFormWidget, &PropertyFormWidget::errorsChanged, this, [this](const QStringList& errors) {
                setSubWidgetErrors(QStringLiteral("property"), errors);
            });
    }

    void DataChannelFormWidget::setSubWidgetErrors(const QString& source, const QStringList& errors)
    {
        m_subWidgetErrorsBySource[source] = errors;
        rebuildDataChannel();
    }

    void DataChannelFormWidget::rebuildDataChannel()
    {
        QStringList subWidgetErrors;
        for (const auto& errors : m_subWidgetErrorsBySource)
        {
            subWidgetErrors << errors;
        }

        if (!m_dataChannelIdFormWidget->dataChannelId().has_value() || !m_propertyFormWidget->property().has_value())
        {
            m_dataChannel = std::nullopt;
            emit dataChannelChanged(m_dataChannel);
            emit errorsChanged(subWidgetErrors);
            return;
        }

        const viscore::datachannel::DataChannelFields fields{ .dataChannelId =
                                                                  *m_dataChannelIdFormWidget->dataChannelId(),
                                                              .property = *m_propertyFormWidget->property() };

        const auto result{ viscore::datachannel::buildDataChannel(fields) };

        m_dataChannel = result.dataChannel;
        emit dataChannelChanged(m_dataChannel);

        QStringList lines{ subWidgetErrors };
        for (const auto& error : result.errors)
        {
            lines << detail::toQString(error.message);
        }
        emit errorsChanged(lines);
    }
} // namespace qvistools
