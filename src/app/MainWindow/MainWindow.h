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
    class LocalIdTabWidget;
    class PmodTabWidget;

    class MainWindow final : public QMainWindow
    {
        Q_OBJECT

    public:
        explicit MainWindow(const dnv::vista::sdk::Gmod& gmod, QWidget* parent = nullptr);

    private:
        void setupStatusBar(const dnv::vista::sdk::Gmod& gmod);
        void setupFileMenu();
        void setupHelpMenu();
        void setupTabs();

        ErrorsPanel* m_errors;
        LocalIdTabWidget* m_localIdTab;
        DataChannelListTabWidget* m_dataChannelListTab;
        PmodTabWidget* m_pmodTab;
    };
} // namespace qvistools
