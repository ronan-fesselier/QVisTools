#include "PmodTabWidget.h"

#include "app/detail/QStringUtils.h"
#include "app/PmodExplorer/PmodTreeItemDelegate.h"
#include "app/PmodExplorer/PmodTreeModel.h"
#include "app/shared/ErrorSources.h"
#include "app/shared/ErrorsPanel.h"
#include "app/shared/ExportFileNaming.h"
#include "app/shared/GmodChipRenderer.h"

#include <viscore/gmod/NodeCategory.h>
#include <viscore/gmod/Pmod.h>

#include <dnv/vista/sdk/core/CodebookName.h>
#include <dnv/vista/sdk/core/GmodPath.h>
#include <dnv/vista/sdk/core/LocalId.h>
#include <dnv/vista/sdk/core/MetadataTag.h>
#include <dnv/vista/sdk/core/ParsingErrors.h>

#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QMessageBox>
#include <QItemSelectionModel>
#include <QPainter>
#include <QPersistentModelIndex>
#include <QPixmap>
#include <QStackedWidget>
#include <QStringList>
#include <QStyle>
#include <QTimer>
#include <QToolButton>
#include <QTreeView>
#include <QVBoxLayout>

#include <algorithm>
#include <set>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace qvistools
{
    namespace
    {
        constexpr int REBUILD_DEBOUNCE_MS{ 300 };

        QString legendHtml(
            const std::set<viscore::gmod::NodeCategory>& categories,
            const std::set<dnv::vista::sdk::CodebookName>& tagCategories)
        {
            if (categories.empty())
            {
                return {};
            }

            QString html{ QStringLiteral(
                "<table cellpadding='2' cellspacing='0'>"
                "<tr><td colspan='2'>&nbsp;<b>Node categories</b></td></tr>") };

            std::vector<viscore::gmod::NodeCategory> sortedByColor{ categories.begin(), categories.end() };
            std::stable_sort(
                sortedByColor.begin(),
                sortedByColor.end(),
                [](viscore::gmod::NodeCategory a, viscore::gmod::NodeCategory b) {
                    return categoryColor(a).name() < categoryColor(b).name();
                });

            for (std::size_t i{ 0 }; i < sortedByColor.size();)
            {
                const auto color{ categoryColor(sortedByColor[i]) };

                QStringList names{ detail::toQString(viscore::gmod::categoryName(sortedByColor[i])) };
                std::size_t j{ i + 1 };
                while (j < sortedByColor.size() && categoryColor(sortedByColor[j]) == color)
                {
                    names << detail::toQString(viscore::gmod::categoryName(sortedByColor[j]));
                    ++j;
                }

                html += QStringLiteral(
                            "<tr>"
                            "<td><span style='background:%1'>&nbsp;&nbsp;&nbsp;</span></td>"
                            "<td>&nbsp;%2</td>"
                            "</tr>")
                            .arg(color.name(), names.join(QStringLiteral(" / ")));

                i = j;
            }

            if (!tagCategories.empty())
            {
                html += QStringLiteral(
                    "<tr><td colspan='2'><hr></td></tr>"
                    "<tr><td colspan='2'>&nbsp;<b>Metadata tags</b></td></tr>");

                for (const auto tagName : tagCategories)
                {
                    const auto prefix{ dnv::vista::sdk::CodebookNames::toPrefix(tagName) };
                    const auto name{ dnv::vista::sdk::CodebookNames::toString(tagName) };
                    html += QStringLiteral(
                                "<tr>"
                                "<td><span style='background:%1'>&nbsp;&nbsp;&nbsp;</span></td>"
                                "<td>&nbsp;%2 (%3)</td>"
                                "</tr>")
                                .arg(tagChipColor(tagName).name(), detail::toQString(name), detail::toQString(prefix));
                }
            }

            return html + QStringLiteral("</table>");
        }

        QString secondaryItemLabel(const dnv::vista::sdk::GmodPath& secondaryItem)
        {
            QStringList parts;
            for (const auto& [depth, name] : secondaryItem.commonNames())
            {
                QString part{ detail::toQString(name) };
                const auto& node{ secondaryItem[depth] };
                if (node.location().has_value())
                {
                    part += QStringLiteral(" ") + detail::toQString(node.location()->value());
                }
                parts << part;
            }

            const auto path{ QStringLiteral("(") + detail::toQString(secondaryItem.toString()) + QStringLiteral(")") };
            return parts.isEmpty() ? path : QStringLiteral("for %1 %2").arg(parts.join(QStringLiteral(" ")), path);
        }

        void collectExpanded(QTreeView* treeView, const QModelIndex& parent, std::vector<QPersistentModelIndex>& out)
        {
            const auto* model{ treeView->model() };
            const auto rows{ model->rowCount(parent) };
            for (int row{ 0 }; row < rows; ++row)
            {
                const auto index{ model->index(row, 0, parent) };
                if (treeView->isExpanded(index))
                {
                    out.emplace_back(index);
                }
                collectExpanded(treeView, index, out);
            }
        }
    } // namespace

    PmodTabWidget::PmodTabWidget(dnv::vista::sdk::VisVersion visVersion, ErrorsPanel* errors, QWidget* parent)
        : QWidget{ parent },
          m_visVersion{ visVersion },
          m_errors{ errors },
          m_rebuildDebounceTimer{ new QTimer{ this } },
          m_treeView{ new QTreeView{ this } },
          m_model{ new PmodTreeModel{ this } },
          m_placeholderLabel{ new QLabel{ tr("Add Data Channels in the Data Channel List tab to see the Pmod"),
                                          this } },
          m_summaryLabel{ new QLabel{ this } },
          m_collapseAllButton{ new QToolButton{ this } },
          m_expandAllButton{ new QToolButton{ this } },
          m_legendButton{ new QToolButton{ this } },
          m_exportPngButton{ new QToolButton{ this } }
    {
        Q_ASSERT(m_errors != nullptr);

        m_rebuildDebounceTimer->setSingleShot(true);
        m_rebuildDebounceTimer->setInterval(REBUILD_DEBOUNCE_MS);
        QObject::connect(m_rebuildDebounceTimer, &QTimer::timeout, this, &PmodTabWidget::rebuildPmod);

        m_treeView->setModel(m_model);
        m_treeView->setHeaderHidden(true);
        m_treeView->setItemDelegate(new PmodTreeItemDelegate{ m_treeView });
        m_treeView->setContextMenuPolicy(Qt::CustomContextMenu);
        QObject::connect(m_treeView, &QTreeView::customContextMenuRequested, this, &PmodTabWidget::showContextMenu);

        m_placeholderLabel->setAlignment(Qt::AlignCenter);

        m_collapseAllButton->setIcon(QIcon{ ":/icons/up.png" });
        m_collapseAllButton->setAutoRaise(true);
        m_collapseAllButton->setToolTip(tr("Collapse all"));
        m_collapseAllButton->setFixedWidth(m_collapseAllButton->sizeHint().width());

        m_expandAllButton->setIcon(QIcon{ ":/icons/down.png" });
        m_expandAllButton->setAutoRaise(true);
        m_expandAllButton->setToolTip(tr("Expand all"));
        m_expandAllButton->setFixedWidth(m_expandAllButton->sizeHint().width());

        m_legendButton->setIcon(QApplication::style()->standardIcon(QStyle::SP_MessageBoxInformation));
        m_legendButton->setAutoRaise(true);
        m_legendButton->setFocusPolicy(Qt::NoFocus);

        m_exportPngButton->setIcon(QApplication::style()->standardIcon(QStyle::SP_DialogSaveButton));
        m_exportPngButton->setAutoRaise(true);
        m_exportPngButton->setToolTip(tr("Export tree as PNG"));
        m_exportPngButton->setFixedWidth(m_exportPngButton->sizeHint().width());

        m_collapseAllButton->setEnabled(false);
        m_expandAllButton->setEnabled(false);
        m_exportPngButton->setEnabled(false);

        setupLayout();
        setupConnections();
    }

    void PmodTabWidget::setVisVersion(dnv::vista::sdk::VisVersion visVersion)
    {
        m_visVersion = visVersion;
        scheduleRebuildPmod();
    }

    void PmodTabWidget::setDataChannels(
        const std::vector<dnv::vista::sdk::transport::datachannel::DataChannel>& dataChannels)
    {
        m_dataChannels = dataChannels;
        scheduleRebuildPmod();
    }

    void PmodTabWidget::setHeader(const std::optional<dnv::vista::sdk::transport::datachannel::Header>& header)
    {
        m_header = header;
        m_model->setShipId(m_header ? detail::toQString(m_header->shipId().toString()) : QString{});
    }

    void PmodTabWidget::showEvent(QShowEvent* event)
    {
        QWidget::showEvent(event);
        flushPendingRebuild();
    }

    void PmodTabWidget::setupLayout()
    {
        auto* stack{ new QStackedWidget{ this } };
        stack->addWidget(m_placeholderLabel);
        stack->addWidget(m_treeView);
        stack->setCurrentWidget(m_placeholderLabel);

        auto* toolbarLayout{ new QHBoxLayout };
        toolbarLayout->addWidget(m_summaryLabel);
        toolbarLayout->addStretch();
        toolbarLayout->addWidget(m_collapseAllButton);
        toolbarLayout->addWidget(m_expandAllButton);
        toolbarLayout->addWidget(m_legendButton);
        toolbarLayout->addWidget(m_exportPngButton);

        auto* layout{ new QVBoxLayout{ this } };
        layout->addLayout(toolbarLayout);
        layout->addWidget(stack);

        QObject::connect(m_model, &PmodTreeModel::modelReset, this, [this, stack]() {
            const auto hasPmod{ m_model->rowCount() > 0 };
            stack->setCurrentWidget(hasPmod ? static_cast<QWidget*>(m_treeView) : m_placeholderLabel);
            if (hasPmod)
            {
                m_treeView->setExpanded(m_model->index(0, 0), true);
            }
            m_legendButton->setToolTip(legendHtml(m_model->visibleCategories(), m_model->visibleTagCategories()));
            m_summaryLabel->setText(
                hasPmod ? tr("%1 channels · %2 nodes").arg(m_dataChannels.size()).arg(m_model->visibleRowCount())
                        : QString{});

            m_collapseAllButton->setEnabled(hasPmod);
            m_expandAllButton->setEnabled(hasPmod);
            m_exportPngButton->setEnabled(hasPmod);
        });

        QObject::connect(m_treeView, &QTreeView::collapsed, this, [this](const QModelIndex& index) {
            if (!index.parent().isValid())
            {
                m_treeView->setExpanded(index, true);
            }
        });
    }

    void PmodTabWidget::setupConnections()
    {
        QObject::connect(m_collapseAllButton, &QToolButton::clicked, this, &PmodTabWidget::collapseAll);
        QObject::connect(m_expandAllButton, &QToolButton::clicked, this, &PmodTabWidget::expandAll);
        QObject::connect(m_exportPngButton, &QToolButton::clicked, this, &PmodTabWidget::exportToPng);
    }

    void PmodTabWidget::scheduleRebuildPmod()
    {
        m_rebuildDebounceTimer->start();
    }

    void PmodTabWidget::rebuildPmod()
    {
        if (m_dataChannels.empty())
        {
            m_errors->setErrors(QString::fromLatin1(ErrorSources::PMOD), {});
            m_model->setPmod(std::nullopt);
            return;
        }

        std::vector<dnv::vista::sdk::LocalId> localIds;
        localIds.reserve(m_dataChannels.size());
        for (const auto& dataChannel : m_dataChannels)
        {
            localIds.push_back(dataChannel.dataChannelId().localId());
        }

        auto result{ viscore::gmod::Pmod::createFromLocalIds(m_visVersion, localIds) };
        if (!result.pmod.has_value())
        {
            QStringList errors;
            for (const auto& error : result.errors)
            {
                errors << detail::toQString(error.message);
            }
            m_errors->setErrors(QString::fromLatin1(ErrorSources::PMOD), errors);
            m_model->setPmod(std::nullopt);
            return;
        }

        QStringList unresolvedPrimaryItems;
        std::unordered_map<const viscore::gmod::PmodNode*, std::vector<std::vector<dnv::vista::sdk::MetadataTag>>>
            tagGroupsByNode;
        std::unordered_set<const viscore::gmod::PmodNode*> secondaryNodes;
        std::unordered_map<
            PmodTreeModel::SecondaryGroupKey,
            std::vector<std::vector<dnv::vista::sdk::MetadataTag>>,
            PmodTreeModel::SecondaryGroupKeyHash>
            tagGroupsBySecondary;
        for (const auto& localId : localIds)
        {
            const auto* primaryNode{ result.pmod->nodeByPath(localId.primaryItem()) };
            if (primaryNode == nullptr)
            {
                unresolvedPrimaryItems << tr("Primary item not found in Pmod: %1")
                                              .arg(detail::toQString(localId.primaryItem().toString()));
                continue;
            }

            if (localId.secondaryItem().has_value())
            {
                const auto label{ secondaryItemLabel(*localId.secondaryItem()) };
                tagGroupsBySecondary[PmodTreeModel::SecondaryGroupKey{ primaryNode, label }].push_back(
                    localId.metadataTags());

                const auto* secondaryNode{ result.pmod->nodeByPath(*localId.secondaryItem()) };
                if (secondaryNode != nullptr)
                {
                    secondaryNodes.insert(secondaryNode);
                }
            }
            else
            {
                tagGroupsByNode[primaryNode].push_back(localId.metadataTags());
            }
        }

        m_errors->setErrors(QString::fromLatin1(ErrorSources::PMOD), unresolvedPrimaryItems);
        m_model->setPmod(
            std::move(result.pmod),
            std::move(tagGroupsByNode),
            std::move(secondaryNodes),
            std::move(tagGroupsBySecondary));
    }

    void PmodTabWidget::flushPendingRebuild()
    {
        if (m_rebuildDebounceTimer->isActive())
        {
            m_rebuildDebounceTimer->stop();
            rebuildPmod();
        }
    }

    void PmodTabWidget::expandRoot()
    {
        m_treeView->setExpanded(m_model->index(0, 0), true);
    }

    void PmodTabWidget::collapseAll()
    {
        m_treeView->collapseAll();
        expandRoot();
    }

    void PmodTabWidget::expandAll()
    {
        m_treeView->expandAll();
    }

    void PmodTabWidget::exportToPng()
    {
        if (!m_model->index(0, 0).isValid())
        {
            return;
        }

        const auto shipId{ m_model->shipId().isEmpty() ? QStringLiteral("unknown") : m_model->shipId() };
        const auto defaultFileName{ ExportFileNaming::defaultExportFileName(
            QStringLiteral("PMOD"), shipId, QStringLiteral("png")) };

        auto fileName{ QFileDialog::getSaveFileName(
            this, tr("Export Pmod tree as PNG"), defaultFileName, tr("PNG images (*.png)")) };
        if (fileName.isEmpty())
        {
            return;
        }
        fileName = ExportFileNaming::ensureExtension(fileName, QStringLiteral("png"));

        std::vector<QPersistentModelIndex> previouslyExpanded;
        collectExpanded(m_treeView, {}, previouslyExpanded);
        const auto previousSelection{ m_treeView->selectionModel()->selection() };
        m_treeView->clearSelection();

        m_treeView->expandAll();
        m_treeView->resizeColumnToContents(0);

        const auto previousVScrollPolicy{ m_treeView->verticalScrollBarPolicy() };
        const auto previousHScrollPolicy{ m_treeView->horizontalScrollBarPolicy() };
        m_treeView->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        m_treeView->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        m_treeView->scrollToTop();

        QModelIndex lastIndex{ m_model->index(0, 0) };
        while (m_model->rowCount(lastIndex) > 0)
        {
            lastIndex = m_model->index(m_model->rowCount(lastIndex) - 1, 0, lastIndex);
        }

        const auto width{ m_treeView->columnWidth(0) + m_treeView->indentation() };
        const auto height{ std::max(m_treeView->visualRect(lastIndex).bottom() + 1, 1) };

        const auto previousSize{ m_treeView->size() };
        m_treeView->resize(width, height);

        QPixmap pixmap{ width, height };
        if (!pixmap.isNull())
        {
            pixmap.fill(m_treeView->palette().color(QPalette::Base));
            QPainter painter{ &pixmap };
            m_treeView->render(&painter);
            painter.end();
        }

        m_treeView->resize(previousSize);
        m_treeView->setVerticalScrollBarPolicy(previousVScrollPolicy);
        m_treeView->setHorizontalScrollBarPolicy(previousHScrollPolicy);
        m_treeView->collapseAll();
        for (const auto& index : previouslyExpanded)
        {
            if (index.isValid())
            {
                m_treeView->setExpanded(index, true);
            }
        }
        expandRoot();
        m_treeView->selectionModel()->select(previousSelection, QItemSelectionModel::Select);

        if (pixmap.isNull() || !pixmap.save(fileName, "PNG"))
        {
            QMessageBox::warning(this, tr("Export failed"), tr("Could not save the image to %1.").arg(fileName));
        }
    }

    void PmodTabWidget::showContextMenu(const QPoint& pos)
    {
        flushPendingRebuild();

        const auto index{ m_treeView->indexAt(pos) };
        if (!index.isValid())
        {
            return;
        }

        const auto chain{ m_model->chainFor(index) };
        if (chain.empty())
        {
            return;
        }

        const auto* delegate{ qobject_cast<PmodTreeItemDelegate*>(m_treeView->itemDelegate()) };
        if (delegate == nullptr)
        {
            return;
        }

        const auto segments{ delegate->buildSegments(index) };
        const auto rowRect{ m_treeView->visualRect(index) };
        const QFontMetrics metrics{ m_treeView->font() };
        const auto hit{ hitTest(metrics, PmodTreeItemDelegate::chipTopLeft(rowRect), segments, pos) };
        if (!hit.has_value() || *hit >= chain.size())
        {
            return;
        }

        const auto* node{ chain[*hit] };

        QMenu menu{ m_treeView };
        auto* copyCodeAction{ menu.addAction(tr("Copy code")) };
        auto* copyPathAction{ menu.addAction(tr("Copy full path")) };

        QObject::connect(copyCodeAction, &QAction::triggered, this, [node]() {
            QApplication::clipboard()->setText(detail::toQString(node->node().code()));
        });
        QObject::connect(copyPathAction, &QAction::triggered, this, [node]() {
            QApplication::clipboard()->setText(detail::toQString(node->pathString()));
        });

        menu.exec(m_treeView->viewport()->mapToGlobal(pos));
    }
} // namespace qvistools
