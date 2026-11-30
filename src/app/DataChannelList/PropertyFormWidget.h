#pragma once

#include <dnv/vista/sdk/transport/datachannel/DataChannel.h>

#include <QGroupBox>
#include <QMap>
#include <QStringList>

#include <optional>

class QCheckBox;
class QLineEdit;

namespace qvistools
{
    class CustomFieldsEditor;
    class DataChannelTypeFieldWidget;
    class FormatFieldWidget;
    class RangeFieldWidget;
    class UnitFieldWidget;

    class PropertyFormWidget final : public QGroupBox
    {
        Q_OBJECT

    public:
        explicit PropertyFormWidget(QWidget* parent = nullptr);

        [[nodiscard]] const std::optional<dnv::vista::sdk::transport::datachannel::Property>& property() const noexcept;

        void clear();

        void setProperty(const dnv::vista::sdk::transport::datachannel::Property& property);

    private:
        void setupLayout();
        void setupConnections();
        void rebuildProperty();
        void setSubWidgetErrors(const QString& source, const QStringList& errors);

        QGroupBox* setupOptionalFieldsGroup();

        DataChannelTypeFieldWidget* m_dataChannelTypeWidget;
        FormatFieldWidget* m_formatWidget;
        RangeFieldWidget* m_rangeWidget;
        UnitFieldWidget* m_unitWidget;

        QCheckBox* m_qualityCodingCheckBox;
        QLineEdit* m_qualityCodingEdit;
        QCheckBox* m_alertPriorityCheckBox;
        QLineEdit* m_alertPriorityEdit;
        QCheckBox* m_nameCheckBox;
        QLineEdit* m_nameEdit;
        QCheckBox* m_remarksCheckBox;
        QLineEdit* m_remarksEdit;

        CustomFieldsEditor* m_customPropertiesEditor;

        QMap<QString, QStringList> m_subWidgetErrorsBySource;

        std::optional<dnv::vista::sdk::transport::datachannel::Property> m_property;

    signals:
        void propertyChanged(const std::optional<dnv::vista::sdk::transport::datachannel::Property>& property);
        void errorsChanged(const QStringList& errors);
    };
} // namespace qvistools
