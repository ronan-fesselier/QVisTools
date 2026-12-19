#include "MainWindow.h"

#include "app/detail/QStringUtils.h"
#include "app/shared/ErrorsPanel.h"
#include "app/shared/ErrorSources.h"
#include "app/DataChannelList/DataChannelListTabWidget.h"
#include "app/Id/LocalIdTabWidget.h"
#include "app/PmodExplorer/PmodTabWidget.h"

#include <dnv/vista/sdk/core/Gmod.h>
#include <dnv/vista/sdk/Version.h>

#include <QAction>
#include <QApplication>
#include <QDialog>
#include <QFrame>
#include <QLabel>
#include <QMenuBar>
#include <QSplitter>
#include <QStatusBar>
#include <QTabWidget>
#include <QVBoxLayout>

#include <iterator>

namespace qvistools
{
    MainWindow::MainWindow(const dnv::vista::sdk::Gmod& gmod, QWidget* parent)
        : QMainWindow{ parent },
          m_errors{ new ErrorsPanel{ this } },
          m_localIdTab{ new LocalIdTabWidget{ gmod, m_errors, this } },
          m_dataChannelListTab{ new DataChannelListTabWidget{ m_localIdTab->idPanel(), m_errors, this } },
          m_pmodTab{ new PmodTabWidget{ gmod.version(), m_errors, this } }
    {
        setupStatusBar(gmod);
        setupFileMenu();
        setupHelpMenu();
        setupTabs();

        QObject::connect(m_localIdTab, &LocalIdTabWidget::gmodChanged, this, [this](const dnv::vista::sdk::Gmod& g) {
            m_pmodTab->setVisVersion(g.version());
        });
        QObject::connect(
            m_dataChannelListTab,
            &DataChannelListTabWidget::dataChannelsChanged,
            m_pmodTab,
            &PmodTabWidget::setDataChannels);
        QObject::connect(
            m_dataChannelListTab, &DataChannelListTabWidget::headerChanged, m_pmodTab, &PmodTabWidget::setHeader);
    }

    void MainWindow::setupStatusBar(const dnv::vista::sdk::Gmod& gmod)
    {
        statusBar()->showMessage(tr("Ready"));

        QObject::connect(statusBar(), &QStatusBar::messageChanged, this, [this](const QString& message) {
            if (message.isEmpty())
            {
                statusBar()->showMessage(tr("Ready"));
            }
        });

        auto* versionLabel{ new QLabel{ this } };
        versionLabel->setFrameStyle(QFrame::NoFrame);
        statusBar()->addPermanentWidget(versionLabel);

        const auto updateVersionLabel{ [versionLabel](const dnv::vista::sdk::Gmod& g) {
            const auto version{ dnv::vista::sdk::VisVersions::toString(g.version()) };
            const auto nodeCount{ std::distance(g.begin(), g.end()) };
            versionLabel->setText(tr("Gmod %1 (%2 nodes)").arg(detail::toQString(version)).arg(nodeCount));
        } };
        updateVersionLabel(gmod);
        QObject::connect(m_localIdTab, &LocalIdTabWidget::gmodChanged, this, updateVersionLabel);
    }

    void MainWindow::setupFileMenu()
    {
        auto* fileMenu{ menuBar()->addMenu(tr("&File")) };

        auto* quitAction{ fileMenu->addAction(tr("&Quit")) };
        quitAction->setShortcut(QKeySequence::Quit);
        quitAction->setStatusTip(tr("Quit the application"));
        QObject::connect(quitAction, &QAction::triggered, qApp, &QApplication::quit);
    }

    void MainWindow::setupHelpMenu()
    {
        auto* helpMenu{ menuBar()->addMenu(tr("&Help")) };

        auto* aboutAction{ helpMenu->addAction(tr("&About")) };
        aboutAction->setStatusTip(tr("About this application"));
        QObject::connect(aboutAction, &QAction::triggered, this, [this]() {
            QDialog dialog{ this };
            dialog.setWindowTitle(tr("About"));
            dialog.setSizeGripEnabled(false);

            auto* titleLabel{ new QLabel{ &dialog } };
            titleLabel->setTextFormat(Qt::RichText);
            titleLabel->setOpenExternalLinks(true);
            titleLabel->setAlignment(Qt::AlignHCenter);
            titleLabel->setText(tr("<h2><a href=\"https://github.com/ronan-fesselier/QVisTools\">QVisTools</a></h2>"));

            auto* infoLabel{ new QLabel{ &dialog } };
            infoLabel->setTextFormat(Qt::RichText);
            infoLabel->setOpenExternalLinks(true);
            infoLabel->setText(
                tr("<table cellspacing=\"6\" cellpadding=\"2\">"
                   "<tr><td align=\"right\">Version:</td><td><b>%1</b></td><td>&nbsp;(MIT)</td></tr>"
                   "<tr><td align=\"right\"><a "
                   "href=\"https://github.com/ronan-fesselier/vista-sdk/tree/feature/cpp/cpp\">DNV Vista "
                   "SDK</a>:</td><td><b>%2</b></td><td>&nbsp;(MIT)</td></tr>"
                   "<tr><td align=\"right\"><a href=\"https://www.qt.io\">Qt</a>:</td><td><b>%3</b></td>"
                   "<td>&nbsp;(LGPLv3)</td></tr>"
                   "<tr><td align=\"right\">Icons:</td><td colspan=\"2\"><a "
                   "href=\"https://icons8.com\">Icons8</a></td></tr>"
                   "</table>")
                    .arg(
                        QApplication::applicationVersion(),
                        QString::fromUtf8(dnv::vista::sdk::version()),
                        QString::fromUtf8(qVersion())));

            auto* layout{ new QVBoxLayout{ &dialog } };
            layout->addWidget(titleLabel);
            layout->addWidget(infoLabel, 0, Qt::AlignHCenter);

            dialog.setFixedSize(dialog.sizeHint());
            dialog.move(window()->frameGeometry().center() - dialog.rect().center());

            dialog.exec();
        });
    }

    void MainWindow::setupTabs()
    {
        auto* tabs{ new QTabWidget{ this } };
        tabs->addTab(m_localIdTab, tr("Local/Universal ID"));
        tabs->addTab(m_dataChannelListTab, tr("Data Channel List"));
        tabs->addTab(m_pmodTab, tr("Pmod"));

        const QList<QStringList> errorSourcesByTab{ { QString::fromLatin1(ErrorSources::PARSE),
                                                      QString::fromLatin1(ErrorSources::LOCAL_ID),
                                                      QString::fromLatin1(ErrorSources::UNIVERSAL_ID) },
                                                    { QString::fromLatin1(ErrorSources::HEADER),
                                                      QString::fromLatin1(ErrorSources::DATA_CHANNEL),
                                                      QString::fromLatin1(ErrorSources::IMPORT) },
                                                    { QString::fromLatin1(ErrorSources::PMOD) } };
        m_errors->setVisibleSources(errorSourcesByTab.value(tabs->currentIndex()));
        QObject::connect(tabs, &QTabWidget::currentChanged, this, [this, errorSourcesByTab](int index) {
            m_errors->setVisibleSources(errorSourcesByTab.value(index));
        });

        auto* vSplitter{ new QSplitter{ Qt::Vertical } };
        vSplitter->setChildrenCollapsible(false);
        vSplitter->addWidget(tabs);
        vSplitter->addWidget(m_errors);
        vSplitter->setStretchFactor(0, 1);
        vSplitter->setStretchFactor(1, 0);

        auto* layout{ new QVBoxLayout };
        layout->addWidget(vSplitter);

        auto* central{ new QWidget{ this } };
        central->setLayout(layout);
        setCentralWidget(central);
    }

} // namespace qvistools
