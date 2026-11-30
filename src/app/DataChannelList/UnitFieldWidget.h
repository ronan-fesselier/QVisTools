#pragma once

#include <dnv/vista/sdk/transport/datachannel/DataChannel.h>

#include <QGroupBox>
#include <QStringList>

#include <optional>

class QLineEdit;

namespace qvistools
{
    class CustomFieldsEditor;

    class UnitFieldWidget final : public QGroupBox
    {
        Q_OBJECT

    public:
        explicit UnitFieldWidget(QWidget* parent = nullptr);

        [[nodiscard]] const std::optional<dnv::vista::sdk::transport::datachannel::Unit>& unit() const noexcept;

        void clear();

        void setUnit(const dnv::vista::sdk::transport::datachannel::Unit& unit);

    private:
        void setupLayout();
        void setupConnections();
        void rebuildUnit();

        QLineEdit* m_unitSymbolEdit;
        QLineEdit* m_quantityNameEdit;
        CustomFieldsEditor* m_customElementsEditor;

        QStringList m_customElementsErrors;
        std::optional<dnv::vista::sdk::transport::datachannel::Unit> m_unit;

    signals:
        void unitChanged(const std::optional<dnv::vista::sdk::transport::datachannel::Unit>& unit);
        void errorsChanged(const QStringList& errors);
    };
} // namespace qvistools
