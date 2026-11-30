#include "IdPanel.h"

#include "app/detail/QStringUtils.h"
#include "app/shared/ErrorSources.h"
#include "LocalIdBuilderWidget.h"
#include "ParseIdWidget.h"
#include "UniversalIdBuilderWidget.h"

#include <QVBoxLayout>

namespace qvistools
{
    IdPanel::IdPanel(dnv::vista::sdk::VisVersion version, QWidget* parent)
        : QGroupBox{ tr("Local ID/Universal ID"), parent },
          m_version{ version },
          m_parseId{ new ParseIdWidget{ this } },
          m_builder{ new LocalIdBuilderWidget{ version, this } },
          m_universalIdBuilder{ new UniversalIdBuilderWidget{ version, this } }
    {
        setupLayout();
        setupConnections();
    }

    void IdPanel::setPrimaryItem(const std::optional<dnv::vista::sdk::GmodPath>& path)
    {
        m_builder->setPrimaryItem(path);
    }

    void IdPanel::setSecondaryItem(const std::optional<dnv::vista::sdk::GmodPath>& path)
    {
        m_builder->setSecondaryItem(path);
    }

    void IdPanel::setVisVersion(dnv::vista::sdk::VisVersion version)
    {
        m_version = version;
        m_builder->setVisVersion(version);
        m_universalIdBuilder->setVisVersion(version);
    }

    QString IdPanel::currentNonVerboseLocalIdText() const noexcept
    {
        return m_builder->currentNonVerboseLocalIdText();
    }

    void IdPanel::setupLayout()
    {
        auto* layout{ new QVBoxLayout{ this } };
        layout->addWidget(m_parseId);
        layout->addWidget(m_builder);
        layout->addWidget(m_universalIdBuilder);
        layout->addStretch(1);
    }

    void IdPanel::setupConnections()
    {
        QObject::connect(m_parseId, &ParseIdWidget::errorsChanged, this, [this](const QStringList& errors) {
            emit errorsChanged(QString::fromLatin1(ErrorSources::PARSE), errors);
        });
        QObject::connect(m_builder, &LocalIdBuilderWidget::errorsChanged, this, [this](const QStringList& errors) {
            emit errorsChanged(QString::fromLatin1(ErrorSources::LOCAL_ID), errors);
        });
        QObject::connect(
            m_universalIdBuilder, &UniversalIdBuilderWidget::errorsChanged, this, [this](const QStringList& errors) {
                emit errorsChanged(QString::fromLatin1(ErrorSources::UNIVERSAL_ID), errors);
            });

        QObject::connect(
            m_builder,
            &LocalIdBuilderWidget::localIdBuilderChanged,
            m_universalIdBuilder,
            &UniversalIdBuilderWidget::setLocalIdBuilder);

        QObject::connect(
            m_builder, &LocalIdBuilderWidget::primaryItemUnmapRequested, this, &IdPanel::primaryItemUnmapRequested);
        QObject::connect(
            m_builder, &LocalIdBuilderWidget::secondaryItemUnmapRequested, this, &IdPanel::secondaryItemUnmapRequested);
        QObject::connect(m_builder, &LocalIdBuilderWidget::revealPathRequested, this, &IdPanel::revealPathRequested);
        QObject::connect(
            m_builder, &LocalIdBuilderWidget::localIdVersionConverted, this, &IdPanel::localIdVersionChanged);

        QObject::connect(m_parseId, &ParseIdWidget::idParsed, this, [this](const viscore::id::ParsedId& parsed) {
            if (parsed.version != m_version)
            {
                emit localIdVersionChanged(parsed.version);
            }

            m_builder->applyParsedId(parsed.primaryItem, parsed.secondaryItem, parsed.tags, parsed.verbose);
            m_universalIdBuilder->setImoNumberText(
                parsed.imoNumberText.has_value() ? detail::toQString(*parsed.imoNumberText) : QString{});
            m_universalIdBuilder->setVerbose(parsed.verbose);
        });
    }
} // namespace qvistools
