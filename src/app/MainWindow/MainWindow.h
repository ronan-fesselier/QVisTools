#pragma once

#include <QMainWindow>

namespace dnv::vista::sdk
{
    class Gmod;
} // namespace dnv::vista::sdk

namespace qvistools
{
    class DataChannelListTabWidget;
    class ErrorsPanel;
    class GmodExplorer;
    class IdPanel;

    class MainWindow final : public QMainWindow
    {
        Q_OBJECT

    public:
        explicit MainWindow(const dnv::vista::sdk::Gmod& gmod, QWidget* parent = nullptr);

    private:
        void setupStatusBar(const dnv::vista::sdk::Gmod& gmod);
        void setupFileMenu();
        void setupHelpMenu();
        void setupLocalIdConnections();
        void setupErrorRouting();
        void setupTabs();

        IdPanel* m_idPanel;
        GmodExplorer* m_explorer;
        ErrorsPanel* m_errors;
        DataChannelListTabWidget* m_dataChannelListTab;
    };
} // namespace qvistools
