#pragma once

#include <dnv/vista/sdk/core/Gmod.h>

#include <QWidget>

namespace qvistools
{
    class ErrorsPanel;
    class GmodExplorer;
    class IdPanel;

    class LocalIdTabWidget final : public QWidget
    {
        Q_OBJECT

    public:
        LocalIdTabWidget(const dnv::vista::sdk::Gmod& gmod, ErrorsPanel* errors, QWidget* parent = nullptr);

        [[nodiscard]] IdPanel* idPanel() const noexcept;

    private:
        void setupLayout();
        void setupConnections();

        ErrorsPanel* m_errors;

        IdPanel* m_idPanel;
        GmodExplorer* m_explorer;

    signals:
        void gmodChanged(const dnv::vista::sdk::Gmod& gmod);
    };
} // namespace qvistools
