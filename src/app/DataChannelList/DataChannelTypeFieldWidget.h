#pragma once

#include <dnv/vista/sdk/transport/datachannel/DataChannel.h>

#include <QGroupBox>
#include <QStringList>

#include <optional>

class QCheckBox;
class QComboBox;
class QLineEdit;

namespace qvistools
{
    class DataChannelTypeFieldWidget final : public QGroupBox
    {
        Q_OBJECT

    public:
        explicit DataChannelTypeFieldWidget(QWidget* parent = nullptr);

        [[nodiscard]] const std::optional<dnv::vista::sdk::transport::datachannel::DataChannelType>& dataChannelType()
            const noexcept;

        void clear();

        void setDataChannelType(const dnv::vista::sdk::transport::datachannel::DataChannelType& dataChannelType);

    private:
        void setupLayout();
        void setupConnections();
        void rebuildDataChannelType();

        QComboBox* m_typeCombo;

        QCheckBox* m_updateCycleCheckBox;
        QLineEdit* m_updateCycleEdit;

        QCheckBox* m_calculationPeriodCheckBox;
        QLineEdit* m_calculationPeriodEdit;

        std::optional<dnv::vista::sdk::transport::datachannel::DataChannelType> m_dataChannelType;

    signals:
        void dataChannelTypeChanged(
            const std::optional<dnv::vista::sdk::transport::datachannel::DataChannelType>& dataChannelType);
        void errorsChanged(const QStringList& errors);
    };
} // namespace qvistools
