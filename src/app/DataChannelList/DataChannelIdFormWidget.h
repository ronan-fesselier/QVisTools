#pragma once

#include <dnv/vista/sdk/transport/datachannel/DataChannel.h>

#include <QGroupBox>
#include <QStringList>

#include <optional>

class QCheckBox;
class QLineEdit;
class QPushButton;

namespace qvistools
{
    class CustomFieldsEditor;

    class DataChannelIdFormWidget final : public QGroupBox
    {
        Q_OBJECT

    public:
        explicit DataChannelIdFormWidget(QWidget* parent = nullptr);

        [[nodiscard]] const std::optional<dnv::vista::sdk::transport::datachannel::DataChannelId>& dataChannelId()
            const noexcept;

        void setLocalIdText(const QString& localIdText);

        void setDataChannelId(const dnv::vista::sdk::transport::datachannel::DataChannelId& dataChannelId);

        void clear();

    private:
        void setupLayout();
        void setupConnections();
        void rebuildDataChannelId();
        void updateLocalIdCustomIndicator();

        QGroupBox* setupNameObjectGroup();

        QLineEdit* m_localIdEdit;
        QPushButton* m_copyFromLocalIdTabButton;
        QLineEdit* m_shortIdEdit;
        QPushButton* m_generateShortIdButton;

        QGroupBox* m_nameObjectBox;
        QLineEdit* m_namingRuleEdit;
        CustomFieldsEditor* m_customNameObjectsEditor;

        std::optional<std::string> m_localIdText;
        QStringList m_customNameObjectsErrors;
        std::optional<dnv::vista::sdk::transport::datachannel::DataChannelId> m_dataChannelId;

    signals:
        void dataChannelIdChanged(
            const std::optional<dnv::vista::sdk::transport::datachannel::DataChannelId>& dataChannelId);
        void errorsChanged(const QStringList& errors);
        void copyFromLocalIdTabRequested();
    };
} // namespace qvistools
