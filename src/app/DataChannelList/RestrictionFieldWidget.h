#pragma once

#include <dnv/vista/sdk/transport/datachannel/DataChannel.h>

#include <QGroupBox>
#include <QStringList>

#include <optional>

class QCheckBox;
class QComboBox;
class QLineEdit;
class QPlainTextEdit;

namespace qvistools
{
    class RestrictionFieldWidget final : public QGroupBox
    {
        Q_OBJECT

    public:
        explicit RestrictionFieldWidget(QWidget* parent = nullptr);

        [[nodiscard]] const std::optional<dnv::vista::sdk::transport::datachannel::Restriction>& restriction()
            const noexcept;

        void clear();

        void setRestriction(const dnv::vista::sdk::transport::datachannel::Restriction& restriction);

    private:
        void setupLayout();
        void setupConnections();
        void rebuildRestriction();

        QGroupBox* setupNumericBoundsGroup();
        QGroupBox* setupLengthGroup();
        QGroupBox* setupDigitsGroup();
        QGroupBox* setupOtherGroup();

        QCheckBox* m_minInclusiveCheckBox;
        QLineEdit* m_minInclusiveEdit;
        QCheckBox* m_maxInclusiveCheckBox;
        QLineEdit* m_maxInclusiveEdit;
        QCheckBox* m_minExclusiveCheckBox;
        QLineEdit* m_minExclusiveEdit;
        QCheckBox* m_maxExclusiveCheckBox;
        QLineEdit* m_maxExclusiveEdit;

        QCheckBox* m_lengthCheckBox;
        QLineEdit* m_lengthEdit;
        QCheckBox* m_minLengthCheckBox;
        QLineEdit* m_minLengthEdit;
        QCheckBox* m_maxLengthCheckBox;
        QLineEdit* m_maxLengthEdit;

        QCheckBox* m_fractionDigitsCheckBox;
        QLineEdit* m_fractionDigitsEdit;
        QCheckBox* m_totalDigitsCheckBox;
        QLineEdit* m_totalDigitsEdit;

        QCheckBox* m_patternCheckBox;
        QLineEdit* m_patternEdit;
        QCheckBox* m_whiteSpaceCheckBox;
        QComboBox* m_whiteSpaceCombo;
        QCheckBox* m_enumerationCheckBox;
        QPlainTextEdit* m_enumerationEdit;

        std::optional<dnv::vista::sdk::transport::datachannel::Restriction> m_restriction;

    signals:
        void restrictionChanged(const std::optional<dnv::vista::sdk::transport::datachannel::Restriction>& restriction);
        void errorsChanged(const QStringList& errors);
    };
} // namespace qvistools
