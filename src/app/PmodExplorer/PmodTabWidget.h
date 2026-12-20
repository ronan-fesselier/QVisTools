#pragma once

#include <dnv/vista/sdk/transport/datachannel/DataChannel.h>
#include <dnv/vista/sdk/core/VisVersions.h>

#include <QWidget>

#include <optional>
#include <vector>

class QLabel;
class QPoint;
class QShowEvent;
class QTimer;
class QToolButton;
class QTreeView;

namespace qvistools
{
    class ErrorsPanel;
    class PmodTreeModel;

    class PmodTabWidget final : public QWidget
    {
        Q_OBJECT

    public:
        explicit PmodTabWidget(dnv::vista::sdk::VisVersion visVersion, ErrorsPanel* errors, QWidget* parent = nullptr);

        void setVisVersion(dnv::vista::sdk::VisVersion visVersion);
        void setDataChannels(const std::vector<dnv::vista::sdk::transport::datachannel::DataChannel>& dataChannels);
        void setHeader(const std::optional<dnv::vista::sdk::transport::datachannel::Header>& header);

    protected:
        virtual void showEvent(QShowEvent* event) override;

    private:
        void setupLayout();
        void setupConnections();
        void scheduleRebuildPmod();
        void rebuildPmod();
        void flushPendingRebuild();

        void expandRoot();
        void collapseAll();
        void expandAll();
        void exportToPng();
        void showContextMenu(const QPoint& pos);

        dnv::vista::sdk::VisVersion m_visVersion;
        std::vector<dnv::vista::sdk::transport::datachannel::DataChannel> m_dataChannels;
        std::optional<dnv::vista::sdk::transport::datachannel::Header> m_header;

        ErrorsPanel* m_errors;
        QTimer* m_rebuildDebounceTimer;
        QTreeView* m_treeView;
        PmodTreeModel* m_model;
        QLabel* m_placeholderLabel;
        QLabel* m_summaryLabel;
        QToolButton* m_collapseAllButton;
        QToolButton* m_expandAllButton;
        QToolButton* m_legendButton;
        QToolButton* m_exportPngButton;
    };
} // namespace qvistools
