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
#include <QHBoxLayout>
#include <QLabel>
#include <QStackedWidget>
#include <QStringList>
#include <QStyle>
#include <QToolButton>
#include <QTreeView>
#include <QVBoxLayout>

#include <array>
#include <set>
#include <unordered_map>
#include <unordered_set>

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
          m_legendButton{ new QToolButton{ this } }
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
