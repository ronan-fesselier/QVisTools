#pragma once

#include <dnv/vista/sdk/transport/datachannel/DataChannel.h>

#include <QGroupBox>
#include <QStringList>

#include <optional>

class QComboBox;

namespace qvistools
{
    class RestrictionFieldWidget;

    class FormatFieldWidget final : public QGroupBox
    {
        Q_OBJECT

    public:
        explicit FormatFieldWidget(QWidget* parent = nullptr);

        [[nodiscard]] const std::optional<dnv::vista::sdk::transport::datachannel::Format>& format() const noexcept;

        void clear();

        void setFormat(const dnv::vista::sdk::transport::datachannel::Format& format);

    private:
        void setupLayout();
        void setupConnections();
        void rebuildFormat();

        QComboBox* m_typeCombo;
        RestrictionFieldWidget* m_restrictionWidget;

        QStringList m_restrictionErrors;
        std::optional<dnv::vista::sdk::transport::datachannel::Format> m_format;

    signals:
        void formatChanged(const std::optional<dnv::vista::sdk::transport::datachannel::Format>& format);
        void errorsChanged(const QStringList& errors);
    };
} // namespace qvistools
