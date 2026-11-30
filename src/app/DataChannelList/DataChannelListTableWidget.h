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

    class DataChannelListTableWidget final : public QGroupBox
    {
        Q_OBJECT

    public:
        explicit DataChannelListTableWidget(QWidget* parent = nullptr);

        [[nodiscard]] const std::vector<dnv::vista::sdk::transport::datachannel::DataChannel>& dataChannels()
            const noexcept;

        [[nodiscard]] DataChannelFormWidget* dataChannelFormWidget() const noexcept;

        void clear();

    private:
        void setupLayout();
        void setupConnections();
        void addCurrentDataChannel();
        void removeRow(int row);
        void refreshTable();

        DataChannelFormWidget* m_formWidget;
        QPushButton* m_addButton;
        QTableWidget* m_table;

        std::vector<dnv::vista::sdk::transport::datachannel::DataChannel> m_dataChannels;

    signals:
        void dataChannelsChanged();
        void errorsChanged(const QStringList& errors);
        void copyFromLocalIdTabRequested();
    };
} // namespace qvistools
