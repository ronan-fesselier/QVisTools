#include "DataChannelListTableWidget.h"

#include "app/detail/QStringUtils.h"
#include "DataChannelFormWidget.h"
#include "DataChannelIdFormWidget.h"

#include <QColor>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QPushButton>
#include <QSizePolicy>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

namespace qvistools
{
    DataChannelListTableWidget::DataChannelListTableWidget(QWidget* parent)
        : QGroupBox{ tr("Data Channels"), parent },
          m_formWidget{ new DataChannelFormWidget{ this } },
          m_addButton{ new QPushButton{ tr("Add"), this } },
          m_table{ new QTableWidget{ this } }
    {
        setupLayout();
        setupConnections();
    }

    const std::vector<dnv::vista::sdk::transport::datachannel::DataChannel>& DataChannelListTableWidget::dataChannels()
        const noexcept
    {
        return m_dataChannels;
    }

    DataChannelFormWidget* DataChannelListTableWidget::dataChannelFormWidget() const noexcept
    {
        return m_formWidget;
    }

    void DataChannelListTableWidget::addDataChannel(
        const dnv::vista::sdk::transport::datachannel::DataChannel& dataChannel)
    {
        m_dataChannels.push_back(dataChannel);
        refreshTable();
        emit dataChannelsChanged();
    }

    void DataChannelListTableWidget::setDataChannels(
        const std::vector<dnv::vista::sdk::transport::datachannel::DataChannel>& dataChannels)
    {
        m_dataChannels = dataChannels;
        refreshTable();
        emit dataChannelsChanged();
    }

    void DataChannelListTableWidget::setSkippedDataChannels(const std::vector<SkippedDataChannel>& skipped)
    {
        m_skippedDataChannels = skipped;
        refreshTable();
    }

    void DataChannelListTableWidget::clear()
    {
        m_dataChannels.clear();
        m_skippedDataChannels.clear();
        refreshTable();
        emit dataChannelsChanged();
    }

    void DataChannelListTableWidget::setupLayout()
    {
        m_addButton->setEnabled(false);

        m_table->setColumnCount(4);
        m_table->setHorizontalHeaderLabels({ tr("LocalID"), tr("ShortID"), tr("Type"), QString{} });
        m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
        m_table->verticalHeader()->setVisible(false);
        m_table->setSelectionMode(QAbstractItemView::NoSelection);
        m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        m_table->setMinimumHeight(240);
        m_table->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        m_table->setToolTip(tr("Double-click a row to load it back into the form above for editing"));

        auto* addButtonRow{ new QHBoxLayout };
        addButtonRow->addStretch(1);
        addButtonRow->addWidget(m_addButton);

        auto* layout{ new QVBoxLayout{ this } };
        layout->addWidget(m_formWidget);
        layout->addLayout(addButtonRow);
        layout->addWidget(m_table);
    }

    void DataChannelListTableWidget::setupConnections()
    {
        QObject::connect(
            m_formWidget, &DataChannelFormWidget::dataChannelChanged, this, [this](const auto& dataChannel) {
                m_addButton->setEnabled(dataChannel.has_value());
            });

        QObject::connect(m_addButton, &QPushButton::clicked, this, &DataChannelListTableWidget::addCurrentDataChannel);

        QObject::connect(
            m_formWidget, &DataChannelFormWidget::errorsChanged, this, &DataChannelListTableWidget::errorsChanged);

        QObject::connect(
            m_formWidget->dataChannelIdFormWidget(),
            &DataChannelIdFormWidget::copyFromLocalIdTabRequested,
            this,
            &DataChannelListTableWidget::copyFromLocalIdTabRequested);

        QObject::connect(m_table, &QTableWidget::cellDoubleClicked, this, [this](int row, int) { editRow(row); });
    }

    void DataChannelListTableWidget::editRow(int row)
    {
        if (row < 0 || static_cast<std::size_t>(row) >= m_dataChannels.size())
        {
            return;
        }

        m_formWidget->setDataChannel(m_dataChannels[static_cast<std::size_t>(row)]);
    }

    void DataChannelListTableWidget::addCurrentDataChannel()
    {
        if (!m_formWidget->dataChannel().has_value())
        {
            return;
        }

        m_dataChannels.push_back(*m_formWidget->dataChannel());
        m_formWidget->clear();
        refreshTable();
        emit dataChannelsChanged();
    }

    void DataChannelListTableWidget::removeRow(int row)
    {
        if (row < 0 || static_cast<std::size_t>(row) >= m_dataChannels.size())
        {
            return;
        }

        m_dataChannels.erase(m_dataChannels.begin() + row);
        refreshTable();
        emit dataChannelsChanged();
    }

    void DataChannelListTableWidget::refreshTable()
    {
        m_table->setRowCount(static_cast<int>(m_dataChannels.size() + m_skippedDataChannels.size()));

        for (std::size_t i{ 0 }; i < m_dataChannels.size(); ++i)
        {
            const auto& dataChannel{ m_dataChannels[i] };
            const auto row{ static_cast<int>(i) };

            m_table->setItem(
                row, 0, new QTableWidgetItem{ detail::toQString(dataChannel.dataChannelId().localId().toString()) });
            m_table->setItem(
                row,
                1,
                new QTableWidgetItem{ dataChannel.dataChannelId().shortId().has_value()
                                          ? detail::toQString(*dataChannel.dataChannelId().shortId())
                                          : QString{} });
            m_table->setItem(
                row, 2, new QTableWidgetItem{ detail::toQString(dataChannel.property().dataChannelType().type()) });

            auto* removeButton{ new QPushButton{ tr("Remove"), m_table } };
            QObject::connect(removeButton, &QPushButton::clicked, this, [this, row]() { removeRow(row); });
            m_table->setCellWidget(row, 3, removeButton);
        }

        for (std::size_t i{ 0 }; i < m_skippedDataChannels.size(); ++i)
        {
            const auto& skipped{ m_skippedDataChannels[i] };
            const auto row{ static_cast<int>(m_dataChannels.size() + i) };

            auto* localIdItem{ new QTableWidgetItem{ skipped.label } };
            auto* shortIdItem{ new QTableWidgetItem{} };
            auto* typeItem{ new QTableWidgetItem{ tr("Skipped: %1").arg(skipped.reason) } };

            for (auto* item : { localIdItem, shortIdItem, typeItem })
            {
                item->setFlags(item->flags() & ~Qt::ItemIsEnabled);
                item->setBackground(QColor{ 0x40, 0x20, 0x20 });
                item->setForeground(QColor{ 0xe0, 0x80, 0x80 });
            }

            m_table->setItem(row, 0, localIdItem);
            m_table->setItem(row, 1, shortIdItem);
            m_table->setItem(row, 2, typeItem);
            m_table->setCellWidget(row, 3, nullptr);
        }
    }
} // namespace qvistools
