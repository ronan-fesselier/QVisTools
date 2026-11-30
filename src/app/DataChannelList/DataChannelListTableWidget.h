#pragma once

#include <dnv/vista/sdk/transport/datachannel/DataChannel.h>

#include <QGroupBox>
#include <QStringList>

#include <vector>

class QPushButton;
class QTableWidget;

namespace qvistools
{
    class DataChannelFormWidget;

    struct SkippedDataChannel
    {
        QString label;
        QString reason;
    };

    class DataChannelListTableWidget final : public QGroupBox
    {
        Q_OBJECT

    public:
        explicit DataChannelListTableWidget(QWidget* parent = nullptr);

        [[nodiscard]] const std::vector<dnv::vista::sdk::transport::datachannel::DataChannel>& dataChannels()
            const noexcept;

        [[nodiscard]] DataChannelFormWidget* dataChannelFormWidget() const noexcept;

        void addDataChannel(const dnv::vista::sdk::transport::datachannel::DataChannel& dataChannel);

        void setDataChannels(const std::vector<dnv::vista::sdk::transport::datachannel::DataChannel>& dataChannels);

        void setSkippedDataChannels(const std::vector<SkippedDataChannel>& skipped);

        void clear();

    private:
        void setupLayout();
        void setupConnections();
        void addCurrentDataChannel();
        void removeRow(int row);
        void editRow(int row);
        void refreshTable();

        DataChannelFormWidget* m_formWidget;
        QPushButton* m_addButton;
        QTableWidget* m_table;

        std::vector<dnv::vista::sdk::transport::datachannel::DataChannel> m_dataChannels;
        std::vector<SkippedDataChannel> m_skippedDataChannels;

    signals:
        void dataChannelsChanged();
        void errorsChanged(const QStringList& errors);
        void copyFromLocalIdTabRequested();
    };
} // namespace qvistools
