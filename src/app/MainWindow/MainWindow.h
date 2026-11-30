#pragma once

#include <QMainWindow>

class QPushButton;

namespace dnv::vista::sdk
{
    class Gmod;
} // namespace dnv::vista::sdk

namespace qvistools
{
    class DataChannelListTableWidget;
    class ErrorsPanel;
    class GmodExplorer;
    class HeaderFormWidget;
    class IdPanel;
    class JsonPreviewWidget;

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
        void importDataChannelListFromFile();

        IdPanel* m_idPanel;
        GmodExplorer* m_explorer;
        HeaderFormWidget* m_headerForm;
        DataChannelListTableWidget* m_dataChannelListTable;
        JsonPreviewWidget* m_jsonPreview;
        QPushButton* m_importButton;
        ErrorsPanel* m_errors;
    };
} // namespace qvistools
