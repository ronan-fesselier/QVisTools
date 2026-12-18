#include "PmodTabWidget.h"

#include "app/detail/QStringUtils.h"
#include "app/PmodExplorer/PmodTreeItemDelegate.h"
#include "app/PmodExplorer/PmodTreeModel.h"
#include "app/shared/GmodChipRenderer.h"

#include <viscore/gmod/NodeCategory.h>
#include <viscore/gmod/Pmod.h>

#include <dnv/vista/sdk/core/CodebookName.h>
#include <dnv/vista/sdk/core/GmodPath.h>
#include <dnv/vista/sdk/core/LocalId.h>
#include <dnv/vista/sdk/core/MetadataTag.h>

#include <QApplication>
#include <QDateTime>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QItemSelectionModel>
#include <QPainter>
#include <QPersistentModelIndex>
#include <QPixmap>
#include <QRegularExpression>
#include <QStackedWidget>
#include <QStringList>
#include <QStyle>
#include <QToolButton>
#include <QTreeView>
#include <QVBoxLayout>

#include <algorithm>
#include <array>
#include <set>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace qvistools
{
    namespace
    {
        QString legendHtml(const std::set<viscore::gmod::NodeCategory>& categories)
        {
            if (categories.empty())
            {
                return {};
            }

            QString html{ QStringLiteral(
                "<table cellpadding='2' cellspacing='0'>"
                "<tr><td colspan='2'>&nbsp;<b>Node categories</b></td></tr>") };

            std::vector<viscore::gmod::NodeCategory> sorted{ categories.begin(), categories.end() };

            for (std::size_t i{ 0 }; i < sorted.size();)
            {
                const auto color{ categoryColor(sorted[i]) };

                QStringList names{ detail::toQString(viscore::gmod::categoryName(sorted[i])) };
                std::size_t j{ i + 1 };
                while (j < sorted.size() && categoryColor(sorted[j]) == color)
                {
                    names << detail::toQString(viscore::gmod::categoryName(sorted[j]));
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

            html += QStringLiteral(
                "<tr><td colspan='2'><hr></td></tr>"
                "<tr><td colspan='2'>&nbsp;<b>Metadata tags</b></td></tr>");

            static constexpr std::array<dnv::vista::sdk::CodebookName, 8> tagNames{
                dnv::vista::sdk::CodebookName::Quantity,    dnv::vista::sdk::CodebookName::Content,
                dnv::vista::sdk::CodebookName::Calculation, dnv::vista::sdk::CodebookName::State,
                dnv::vista::sdk::CodebookName::Command,     dnv::vista::sdk::CodebookName::Type,
                dnv::vista::sdk::CodebookName::Position,    dnv::vista::sdk::CodebookName::Detail
            };

            for (const auto tagName : tagNames)
            {
                const auto prefix{ dnv::vista::sdk::CodebookNames::toPrefix(tagName) };
                html += QStringLiteral(
                            "<tr>"
                            "<td><span style='background:%1'>&nbsp;&nbsp;&nbsp;</span></td>"
                            "<td>&nbsp;%2</td>"
                            "</tr>")
                            .arg(tagChipColor(tagName).name(), detail::toQString(prefix));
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

    PmodTabWidget::PmodTabWidget(dnv::vista::sdk::VisVersion visVersion, QWidget* parent)
        : QWidget{ parent },
          m_visVersion{ visVersion },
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
        m_treeView->setModel(m_model);
        m_treeView->setHeaderHidden(true);
        m_treeView->setItemDelegate(new PmodTreeItemDelegate{ m_treeView });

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
            m_legendButton->setToolTip(legendHtml(m_model->visibleCategories()));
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
        auto sanitizedShipId{ shipId };
        sanitizedShipId.replace(QRegularExpression{ QStringLiteral("[^A-Za-z0-9._-]") }, QStringLiteral("_"));

        const auto defaultFileName{ QStringLiteral("PMOD_") + sanitizedShipId + QStringLiteral("_") +
                                    QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss")) +
                                    QStringLiteral(".png") };

        auto fileName{ QFileDialog::getSaveFileName(
            this, tr("Export Pmod tree as PNG"), defaultFileName, tr("PNG images (*.png)")) };
        if (fileName.isEmpty())
        {
            return;
        }
        if (!fileName.endsWith(QStringLiteral(".png"), Qt::CaseInsensitive))
        {
            fileName += QStringLiteral(".png");
        }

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
        while (m_treeView->model()->rowCount(lastIndex) > 0)
        {
            lastIndex = m_treeView->model()->index(m_treeView->model()->rowCount(lastIndex) - 1, 0, lastIndex);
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

    void PmodTabWidget::setVisVersion(dnv::vista::sdk::VisVersion visVersion)
    {
        m_visVersion = visVersion;
        rebuildPmod();
    }

    void PmodTabWidget::setDataChannels(
        const std::vector<dnv::vista::sdk::transport::datachannel::DataChannel>& dataChannels)
    {
        m_dataChannels = dataChannels;
        rebuildPmod();
    }

    void PmodTabWidget::setHeader(const std::optional<dnv::vista::sdk::transport::datachannel::Header>& header)
    {
        m_header = header;
        m_model->setShipId(m_header ? detail::toQString(m_header->shipId().toString()) : QString{});
    }

    void PmodTabWidget::rebuildPmod()
    {
        if (m_dataChannels.empty())
        {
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
            m_model->setPmod(std::nullopt);
            return;
        }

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

        m_model->setPmod(
            std::move(result.pmod),
            std::move(tagGroupsByNode),
            std::move(secondaryNodes),
            std::move(tagGroupsBySecondary));
    }
} // namespace qvistools
