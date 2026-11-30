#pragma once

#include <dnv/vista/sdk/transport/datachannel/DataChannel.h>

#include <QGroupBox>
#include <QMap>
#include <QStringList>

#include <optional>

namespace qvistools
{
    class DataChannelIdFormWidget;
    class PropertyFormWidget;

    class DataChannelFormWidget final : public QGroupBox
    {
        Q_OBJECT

    public:
        explicit DataChannelFormWidget(QWidget* parent = nullptr);

        [[nodiscard]] const std::optional<dnv::vista::sdk::transport::datachannel::DataChannel>& dataChannel()
            const noexcept;

        [[nodiscard]] DataChannelIdFormWidget* dataChannelIdFormWidget() const noexcept;

        void clear();

        void setDataChannel(const dnv::vista::sdk::transport::datachannel::DataChannel& dataChannel);

    private:
        void setupLayout();
        void setupConnections();
        void rebuildDataChannel();
        void setSubWidgetErrors(const QString& source, const QStringList& errors);

        DataChannelIdFormWidget* m_dataChannelIdFormWidget;
        PropertyFormWidget* m_propertyFormWidget;

        QMap<QString, QStringList> m_subWidgetErrorsBySource;

        std::optional<dnv::vista::sdk::transport::datachannel::DataChannel> m_dataChannel;

    signals:
        void dataChannelChanged(const std::optional<dnv::vista::sdk::transport::datachannel::DataChannel>& dataChannel);
        void errorsChanged(const QStringList& errors);
    };
} // namespace qvistools
