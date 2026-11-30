#pragma once

#include <dnv/vista/sdk/transport/datachannel/DataChannel.h>

#include <QGroupBox>
#include <QStringList>

#include <optional>

class QLineEdit;

namespace qvistools
{
    class RangeFieldWidget final : public QGroupBox
    {
        Q_OBJECT

    public:
        explicit RangeFieldWidget(QWidget* parent = nullptr);

        [[nodiscard]] const std::optional<dnv::vista::sdk::transport::datachannel::Range>& range() const noexcept;

        void clear();

        void setRange(const dnv::vista::sdk::transport::datachannel::Range& range);

    private:
        void setupLayout();
        void setupConnections();
        void rebuildRange();

        QLineEdit* m_lowEdit;
        QLineEdit* m_highEdit;

        std::optional<dnv::vista::sdk::transport::datachannel::Range> m_range;

    signals:
        void rangeChanged(const std::optional<dnv::vista::sdk::transport::datachannel::Range>& range);
        void errorsChanged(const QStringList& errors);
    };
} // namespace qvistools
