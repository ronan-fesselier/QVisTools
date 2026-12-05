#include "LocalIdTabWidget.h"

#include "app/GmodExplorer/GmodExplorer.h"
#include "app/shared/ErrorsPanel.h"
#include "IdPanel.h"

#include <dnv/vista/sdk/core/GmodPath.h>

#include <QSplitter>
#include <QVBoxLayout>

namespace qvistools
{
    LocalIdTabWidget::LocalIdTabWidget(const dnv::vista::sdk::Gmod& gmod, ErrorsPanel* errors, QWidget* parent)
        : QWidget{ parent },
          m_errors{ errors },
          m_idPanel{ new IdPanel{ gmod.version(), this } },
          m_explorer{ new GmodExplorer{ gmod, this } }
    {
        setupLayout();
        setupConnections();
    }

    IdPanel* LocalIdTabWidget::idPanel() const noexcept
    {
        return m_idPanel;
    }

    void LocalIdTabWidget::setupLayout()
    {
        auto* splitter{ new QSplitter{ Qt::Horizontal } };
        splitter->setChildrenCollapsible(false);
        splitter->addWidget(m_idPanel);
        splitter->addWidget(m_explorer);

        auto* layout{ new QVBoxLayout{ this } };
        layout->addWidget(splitter);
    }

    void LocalIdTabWidget::setupConnections()
    {
        QObject::connect(
            m_explorer,
            &GmodExplorer::nodeMapped,
            this,
            [this](const dnv::vista::sdk::GmodPath& path, GmodExplorer::MapTarget target) {
                switch (target)
                {
                    case GmodExplorer::MapTarget::Primary:
                        m_idPanel->setPrimaryItem(path);
                        break;
                    case GmodExplorer::MapTarget::Secondary:
                        m_idPanel->setSecondaryItem(path);
                        break;
                }
            });

        QObject::connect(m_explorer, &GmodExplorer::gmodChanged, this, [this](const dnv::vista::sdk::Gmod& g) {
            m_idPanel->setVisVersion(g.version());
        });
        QObject::connect(m_explorer, &GmodExplorer::gmodChanged, this, &LocalIdTabWidget::gmodChanged);

        QObject::connect(m_idPanel, &IdPanel::primaryItemUnmapRequested, this, [this]() {
            m_idPanel->setPrimaryItem(std::nullopt);
        });
        QObject::connect(m_idPanel, &IdPanel::secondaryItemUnmapRequested, this, [this]() {
            m_idPanel->setSecondaryItem(std::nullopt);
        });

        QObject::connect(m_idPanel, &IdPanel::localIdVersionChanged, this, [this](dnv::vista::sdk::VisVersion version) {
            m_explorer->setVisVersion(version);
        });

        QObject::connect(m_idPanel, &IdPanel::revealPathRequested, this, [this](const dnv::vista::sdk::GmodPath& path) {
            m_explorer->revealPath(path);
        });

        QObject::connect(
            m_idPanel, &IdPanel::errorsChanged, this, [this](const QString& source, const QStringList& errors) {
                m_errors->setErrors(source, errors);
            });
    }
} // namespace qvistools
