#include "LocalIdBuilderWidget.h"

#include "app/detail/LocalIdHighlighting.h"
#include "app/detail/QStringUtils.h"
#include "GmodPathItemSlot.h"
#include "IdLayoutConstants.h"
#include "LocalIdConversionDialog.h"
#include "MetadataTagRow.h"

#include <viscore/codebooks/CodebookValues.h>
#include <viscore/gmod/NodeCategory.h>
#include <viscore/id/LocalId.h>

#include <dnv/vista/sdk/core/Codebooks.h>
#include <dnv/vista/sdk/core/LocalId.h>
#include <dnv/vista/sdk/core/VIS.h>

#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPalette>
#include <QPushButton>
#include <QStringList>
#include <QVBoxLayout>

#include <algorithm>
#include <array>
#include <exception>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace qvistools
{
    namespace
    {
        QLabel* makeSeparatorLabel(const QString& text, QWidget* parent)
        {
            auto* label{ new QLabel{ text, parent } };
            label->setStyleSheet(QStringLiteral("color: palette(window-text);"));
            return label;
        }

        QString versionLabelText(dnv::vista::sdk::VisVersion version)
        {
            return QStringLiteral("/ dnv-v2 / vis-%1 /")
                .arg(detail::toQString(dnv::vista::sdk::VisVersions::toString(version)));
        }

        void fillSlot(GmodPathItemSlot& slot, const std::optional<dnv::vista::sdk::GmodPath>& path)
        {
            if (!path.has_value())
            {
                slot.clear();
                slot.setToolTip({});
                return;
            }

            const auto& metadata{ path->node().metadata() };
            const auto name{ metadata.commonName().has_value() ? std::string_view(*metadata.commonName())
                                                               : metadata.name() };
            slot.setToolTip(detail::toQString(name));

            const std::string shortPath{ path->toString() };

            std::vector<std::string> codes;
            std::size_t start{ 0 };
            for (std::size_t i{ 0 }; i <= shortPath.size(); ++i)
            {
                if (i == shortPath.size() || shortPath[i] == '/')
                {
                    if (i > start)
                    {
                        codes.emplace_back(shortPath.substr(start, i - start));
                    }
                    start = i + 1;
                }
            }

            std::vector<ChipSegment> segments;
            for (const auto& code : codes)
            {
                const dnv::vista::sdk::GmodNode* foundNode{ nullptr };
                for (std::size_t i{ 0 }; i < path->length(); ++i)
                {
                    const auto& node{ (*path)[i] };
                    const auto nodeCode{ node.toString() };
                    if (code == nodeCode || code.rfind(nodeCode + "-", 0) == 0)
                    {
                        foundNode = &node;
                        break;
                    }
                }

                const auto category{ foundNode ? viscore::gmod::categoryOf(*foundNode)
                                               : viscore::gmod::NodeCategory::Other };
                const bool isMappable{ foundNode != nullptr && foundNode->isMappable() };
                const auto icon{ isMappable ? ChipIcon::Unlink : ChipIcon::None };
                segments.push_back({ QString::fromStdString(code), categoryColor(category), category, icon });
            }

            slot.setChips(*path, std::move(segments));
        }
    } // namespace

    LocalIdBuilderWidget::LocalIdBuilderWidget(dnv::vista::sdk::VisVersion version, QWidget* parent)
        : QGroupBox{ tr("Local ID builder"), parent },
          m_version{ version },
          m_versionLabel{ makeSeparatorLabel(versionLabelText(version), this) },
          m_primaryItemSlot{ new GmodPathItemSlot{ tr("Primary"), this } },
          m_secondaryItemSlot{ new GmodPathItemSlot{ tr("Secondary"), this } },
          m_metadataRows{},
          m_verboseCheckBox{ new QCheckBox{ tr("Verbose"), this } },
          m_localIdValue{ new QLabel{ this } },
          m_copyButton{ new QPushButton{ tr("Copy"), this } },
          m_convertButton{ new QPushButton{ tr("Convert..."), this } }
    {
        setupLayout();
        setupConnections();
        rebuildMetadataRows();
    }

    void LocalIdBuilderWidget::setPrimaryItem(const std::optional<dnv::vista::sdk::GmodPath>& path)
    {
        m_primaryPath = path;
        fillSlot(*m_primaryItemSlot, path);
        rebuildLocalId();
    }

    void LocalIdBuilderWidget::setSecondaryItem(const std::optional<dnv::vista::sdk::GmodPath>& path)
    {
        m_secondaryPath = path;
        fillSlot(*m_secondaryItemSlot, path);
        rebuildLocalId();
    }

    void LocalIdBuilderWidget::applyParsedId(
        const std::optional<dnv::vista::sdk::GmodPath>& primaryItem,
        const std::optional<dnv::vista::sdk::GmodPath>& secondaryItem,
        const std::vector<std::pair<dnv::vista::sdk::CodebookName, std::string>>& tags,
        bool verbose)
    {
        m_primaryPath = primaryItem;
        m_secondaryPath = secondaryItem;
        fillSlot(*m_primaryItemSlot, m_primaryPath);
        fillSlot(*m_secondaryItemSlot, m_secondaryPath);

        m_verboseCheckBox->setChecked(verbose);

        for (auto* row : m_metadataRows)
        {
            if (row == nullptr)
            {
                continue;
            }

            const auto tagIt{ std::find_if(
                tags.begin(), tags.end(), [row](const auto& tag) { return tag.first == row->codebookName(); }) };

            row->setValue(tagIt != tags.end() ? detail::toQString(tagIt->second) : QString{});
        }

        rebuildLocalId();
    }

    void LocalIdBuilderWidget::applyConvertedBuilder(const dnv::vista::sdk::LocalIdBuilder& builder)
    {
        std::vector<std::pair<dnv::vista::sdk::CodebookName, std::string>> tags;
        for (const auto& tag : builder.metadataTags())
        {
            tags.emplace_back(tag.name(), tag.value());
        }

        applyParsedId(builder.primaryItem(), builder.secondaryItem(), tags, builder.isVerboseMode());
    }

    void LocalIdBuilderWidget::setVisVersion(dnv::vista::sdk::VisVersion version)
    {
        m_version = version;
        m_versionLabel->setText(versionLabelText(version));

        m_primaryPath.reset();
        m_secondaryPath.reset();
        m_primaryItemSlot->clear();
        m_secondaryItemSlot->clear();

        rebuildMetadataRows();
    }

    QString LocalIdBuilderWidget::currentNonVerboseLocalIdText() const noexcept
    {
        if (!m_currentBuilder.has_value())
        {
            return {};
        }
        return detail::toQString(m_currentBuilder->withVerboseMode(false).build().toString());
    }

    void LocalIdBuilderWidget::setupLayout()
    {
        auto* grid{ new QGridLayout{ this } };

        int col = 0;
        grid->addWidget(m_versionLabel, 0, col++);
        grid->addWidget(m_primaryItemSlot, 0, col++);
        grid->addWidget(makeSeparatorLabel(QStringLiteral("/ sec /"), this), 0, col++);
        grid->addWidget(m_secondaryItemSlot, 0, col++);
        grid->addWidget(makeSeparatorLabel(QStringLiteral("/ meta"), this), 0, col++);

        m_metadataColumn = col;

        grid->setColumnStretch(m_metadataColumn, 1);
        grid->setRowStretch(static_cast<int>(viscore::codebooks::DISPLAYED_CODEBOOKS.size()), 1);

        const auto resultRow{ static_cast<int>(viscore::codebooks::DISPLAYED_CODEBOOKS.size()) };

        m_localIdValue->setTextFormat(Qt::RichText);
        m_localIdValue->setTextInteractionFlags(Qt::TextSelectableByMouse);

        auto* localIdLabel{ new QLabel{ tr("Local ID"), this } };
        localIdLabel->setFixedWidth(ID_LABEL_WIDTH);

        auto* localIdLayout{ new QHBoxLayout };
        localIdLayout->addWidget(localIdLabel);
        localIdLayout->addWidget(m_localIdValue, 1);
        localIdLayout->addWidget(m_verboseCheckBox);
        localIdLayout->addWidget(m_copyButton);
        localIdLayout->addWidget(m_convertButton);
        grid->addLayout(localIdLayout, resultRow, 0, 1, m_metadataColumn + 1);

        grid->setRowStretch(resultRow + 1, 1);
    }

    void LocalIdBuilderWidget::setupConnections()
    {
        QObject::connect(
            m_primaryItemSlot,
            &GmodPathItemSlot::unmapRequested,
            this,
            &LocalIdBuilderWidget::primaryItemUnmapRequested);
        QObject::connect(
            m_secondaryItemSlot,
            &GmodPathItemSlot::unmapRequested,
            this,
            &LocalIdBuilderWidget::secondaryItemUnmapRequested);

        QObject::connect(m_verboseCheckBox, &QCheckBox::toggled, this, &LocalIdBuilderWidget::rebuildLocalId);

        QObject::connect(
            m_copyButton, &QPushButton::clicked, this, [this]() { QApplication::clipboard()->setText(m_localIdText); });

        QObject::connect(m_convertButton, &QPushButton::clicked, this, &LocalIdBuilderWidget::convertToAnotherVersion);

        QObject::connect(
            m_primaryItemSlot, &GmodPathItemSlot::pathEdited, this, [this](const dnv::vista::sdk::GmodPath& path) {
                setPrimaryItem(path);
            });
        QObject::connect(
            m_secondaryItemSlot, &GmodPathItemSlot::pathEdited, this, [this](const dnv::vista::sdk::GmodPath& path) {
                setSecondaryItem(path);
            });

        QObject::connect(
            m_primaryItemSlot,
            &GmodPathItemSlot::revealInTreeRequested,
            this,
            &LocalIdBuilderWidget::revealPathRequested);
        QObject::connect(
            m_secondaryItemSlot,
            &GmodPathItemSlot::revealInTreeRequested,
            this,
            &LocalIdBuilderWidget::revealPathRequested);
    }

    void LocalIdBuilderWidget::rebuildMetadataRows()
    {
        auto* grid{ qobject_cast<QGridLayout*>(layout()) };

        for (auto& row : m_metadataRows)
        {
            if (row != nullptr)
            {
                grid->removeWidget(row);
                row->hide();
                row->deleteLater();
                row = nullptr;
            }
        }

        const auto& vis{ dnv::vista::sdk::VIS::instance() };
        const auto& codebooks{ vis.codebooks(m_version) };

        std::array<std::vector<std::string>, viscore::codebooks::DISPLAYED_CODEBOOKS.size()> standardValuesPerCodebook;

        const QFontMetrics metrics{ font() };
        int maxValueWidth{ 0 };
        int maxPrefixLabelWidth{ 0 };

        for (std::size_t i{ 0 }; i < viscore::codebooks::DISPLAYED_CODEBOOKS.size(); ++i)
        {
            standardValuesPerCodebook[i] =
                viscore::codebooks::standardValuesOf(codebooks, viscore::codebooks::DISPLAYED_CODEBOOKS[i]);

            for (const auto& value : standardValuesPerCodebook[i])
            {
                maxValueWidth = std::max(maxValueWidth, metrics.horizontalAdvance(detail::toQString(value)));
            }

            const auto prefix{ dnv::vista::sdk::CodebookNames::toPrefix(viscore::codebooks::DISPLAYED_CODEBOOKS[i]) };
            maxPrefixLabelWidth = std::max(
                maxPrefixLabelWidth,
                metrics.horizontalAdvance(QStringLiteral("/ %1 -").arg(detail::toQString(prefix))));
        }

        constexpr int VALUE_FIELD_PADDING{ 32 };
        constexpr int PREFIX_LABEL_PADDING{ 8 };

        for (std::size_t i{ 0 }; i < viscore::codebooks::DISPLAYED_CODEBOOKS.size(); ++i)
        {
            auto* row{ new MetadataTagRow{
                viscore::codebooks::DISPLAYED_CODEBOOKS[i], standardValuesPerCodebook[i], this } };
            row->setValueFieldMinimumWidth(maxValueWidth + VALUE_FIELD_PADDING);
            row->setPrefixLabelFixedWidth(maxPrefixLabelWidth + PREFIX_LABEL_PADDING);

            m_metadataRows[i] = row;
            grid->addWidget(row, static_cast<int>(i), m_metadataColumn);
            QObject::connect(row, &MetadataTagRow::valueChanged, this, [this](auto, auto) { rebuildLocalId(); });
        }

        rebuildLocalId();
    }

    void LocalIdBuilderWidget::rebuildLocalId()
    {
        m_localIdText.clear();
        m_currentBuilder.reset();
        m_copyButton->setEnabled(false);
        m_convertButton->setEnabled(false);

        std::vector<std::pair<dnv::vista::sdk::CodebookName, std::string>> tags;
        for (const auto* row : m_metadataRows)
        {
            if (row == nullptr)
            {
                continue;
            }

            const auto text{ row->value().trimmed().toStdString() };
            if (!text.empty())
            {
                tags.emplace_back(row->codebookName(), text);
            }
        }

        auto builderResult{ viscore::id::buildLocalIdBuilder(
            m_version, m_primaryPath, m_secondaryPath, tags, m_verboseCheckBox->isChecked()) };

        if (!builderResult.builder.has_value())
        {
            m_localIdValue->setText(tr("(invalid)"));

            QStringList lines;
            for (const auto& error : builderResult.errors)
            {
                lines << detail::toQString(error.message);
            }
            emit errorsChanged(lines);
            emit localIdBuilderChanged(std::nullopt);
            return;
        }

        try
        {
            m_localIdText = detail::toQString(builderResult.builder->build().toString());
        }
        catch (const std::exception& e)
        {
            m_localIdValue->setText(tr("(invalid)"));
            emit errorsChanged({ detail::toQString(e.what()) });
            emit localIdBuilderChanged(std::nullopt);
            return;
        }

        m_localIdValue->setText(detail::highlightCustomMetadataTags(m_localIdText));
        m_copyButton->setEnabled(true);
        m_convertButton->setEnabled(m_version != dnv::vista::sdk::VIS::instance().latest());
        m_currentBuilder = builderResult.builder;

        emit errorsChanged({});
        emit localIdBuilderChanged(builderResult.builder);
    }

    void LocalIdBuilderWidget::convertToAnotherVersion()
    {
        if (!m_currentBuilder.has_value())
        {
            return;
        }

        LocalIdConversionDialog dialog{ *m_currentBuilder, this };
        if (dialog.exec() != QDialog::Accepted)
        {
            return;
        }

        const auto convertedBuilder{ dialog.result() };
        const auto targetVersion{ *convertedBuilder.version() };

        emit localIdVersionConverted(targetVersion);
        applyConvertedBuilder(convertedBuilder);
    }
} // namespace qvistools
