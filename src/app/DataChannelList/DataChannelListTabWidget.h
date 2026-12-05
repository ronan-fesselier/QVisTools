#pragma once

#include <QWidget>

class QPushButton;

namespace qvistools
{
    class DataChannelListTableWidget;
    class ErrorsPanel;
    class HeaderFormWidget;
    class IdPanel;
    class JsonPreviewWidget;

    class DataChannelListTabWidget final : public QWidget
    {
        Q_OBJECT

    public:
        DataChannelListTabWidget(IdPanel* idPanel, ErrorsPanel* errors, QWidget* parent = nullptr);

    private:
        void setupLayout();
        void setupConnections();
        void importDataChannelListFromFile();
        void clearImportErrorsIfNotImporting();
        void clearAll();

        IdPanel* m_idPanel;
        ErrorsPanel* m_errors;

        HeaderFormWidget* m_headerForm;
        DataChannelListTableWidget* m_dataChannelListTable;
        JsonPreviewWidget* m_jsonPreview;
        QPushButton* m_importButton;
        QPushButton* m_clearButton;

        bool m_isImporting{ false };
    };
} // namespace qvistools
