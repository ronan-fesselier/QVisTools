#pragma once

#include <dnv/vista/sdk/transport/datachannel/DataChannel.h>

#include <QGroupBox>
#include <QStringList>

#include <optional>

class QCheckBox;
class QDateTimeEdit;
class QLineEdit;
class QToolButton;

namespace qvistools
{
    class CustomFieldsEditor;

    class HeaderFormWidget final : public QGroupBox
    {
        Q_OBJECT

    public:
        explicit HeaderFormWidget(QWidget* parent = nullptr);

        [[nodiscard]] const std::optional<dnv::vista::sdk::transport::datachannel::Header>& header() const noexcept;

        void setHeader(const dnv::vista::sdk::transport::datachannel::Header& header);
        void clear();

    private:
        void setupLayout();
        void setupConnections();
        void rebuildHeader();

        QWidget* setupShipIdField();
        QGroupBox* setupConfigurationReferenceGroup();
        QGroupBox* setupVersionInformationGroup();
        QGroupBox* setupAuthorGroup();
        QGroupBox* setupDateCreatedGroup();
        CustomFieldsEditor* setupCustomHeadersGroup();

        QLineEdit* m_shipIdEdit;
        QLineEdit* m_configurationIdEdit;
        QCheckBox* m_configurationVersionCheckBox;
        QLineEdit* m_configurationVersionEdit;
        QDateTimeEdit* m_configurationTimeStampEdit;
        QToolButton* m_configurationTimeStampNowButton;

        QGroupBox* m_versionInformationBox;
        QLineEdit* m_namingRuleEdit;
        QLineEdit* m_namingSchemeVersionEdit;
        QLineEdit* m_referenceUrlEdit;

        QGroupBox* m_authorBox;
        QLineEdit* m_authorEdit;

        QGroupBox* m_dateCreatedBox;
        QDateTimeEdit* m_dateCreatedEdit;
        QToolButton* m_dateCreatedNowButton;

        CustomFieldsEditor* m_customHeadersEditor;
        QStringList m_customHeadersErrors;

        std::optional<dnv::vista::sdk::transport::datachannel::Header> m_header;

    signals:
        void headerChanged(const std::optional<dnv::vista::sdk::transport::datachannel::Header>& header);
        void errorsChanged(const QStringList& errors);
    };
} // namespace qvistools
