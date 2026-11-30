#include "MainWindow.h"

#include "app/detail/QStringUtils.h"
#include "app/shared/ErrorsPanel.h"
#include "app/shared/ErrorSources.h"
#include "app/DataChannelList/DataChannelFormWidget.h"
#include "app/DataChannelList/DataChannelIdFormWidget.h"
#include "app/DataChannelList/DataChannelListTableWidget.h"
#include "app/DataChannelList/HeaderFormWidget.h"
#include "app/DataChannelList/JsonPreviewWidget.h"
#include "app/GmodExplorer/GmodExplorer.h"
#include "app/Id/IdPanel.h"
#include "app/json/JsonSchemaValidator.h"

#include <viscore/transport/datachannel/Import.h>

#include <dnv/vista/sdk/core/Gmod.h>
#include <dnv/vista/sdk/core/GmodPath.h>
#include <dnv/vista/sdk/transport/serialization/json/datachannel/Extensions.h>
#include <dnv/vista/sdk/Version.h>

#include <SchemasRegistry.h>

#include <QAction>
#include <QApplication>
#include <QDialog>
#include <QFile>
#include <QFileDialog>
#include <QFrame>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QSplitter>
#include <QStatusBar>
#include <QTabWidget>
#include <QTextStream>
#include <QVBoxLayout>

#include <iterator>

namespace qvistools
{
    MainWindow::MainWindow(const dnv::vista::sdk::Gmod& gmod, QWidget* parent)
        : QMainWindow{ parent },
          m_idPanel{ new IdPanel{ gmod.version(), this } },
          m_explorer{ new GmodExplorer{ gmod, this } },
          m_headerForm{ new HeaderFormWidget{ this } },
          m_dataChannelListTable{ new DataChannelListTableWidget{ this } },
          m_jsonPreview{ new JsonPreviewWidget{ this } },
          m_importButton{ new QPushButton{ tr("Import..."), this } },
          m_errors{ new ErrorsPanel{ this } }
    {
        setupStatusBar(gmod);
        setupFileMenu();
        setupHelpMenu();
        setupLocalIdConnections();
        setupErrorRouting();
        setupTabs();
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
        QObject::connect(m_explorer, &GmodExplorer::gmodChanged, this, updateVersionLabel);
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

    void MainWindow::setupLocalIdConnections()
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
    }

    void MainWindow::setupErrorRouting()
    {
        QObject::connect(
            m_idPanel, &IdPanel::errorsChanged, this, [this](const QString& source, const QStringList& errors) {
                m_errors->setErrors(source, errors);
            });
        QObject::connect(m_headerForm, &HeaderFormWidget::errorsChanged, this, [this](const QStringList& errors) {
            m_errors->setErrors(QString::fromLatin1(ErrorSources::HEADER), errors);
        });
        QObject::connect(
            m_dataChannelListTable,
            &DataChannelListTableWidget::errorsChanged,
            this,
            [this](const QStringList& errors) {
                m_errors->setErrors(QString::fromLatin1(ErrorSources::DATA_CHANNEL), errors);
            });

        QObject::connect(m_headerForm, &HeaderFormWidget::headerChanged, m_jsonPreview, &JsonPreviewWidget::setHeader);

        QObject::connect(m_dataChannelListTable, &DataChannelListTableWidget::dataChannelsChanged, this, [this]() {
            m_jsonPreview->setDataChannels(m_dataChannelListTable->dataChannels());
        });

        QObject::connect(
            m_dataChannelListTable, &DataChannelListTableWidget::copyFromLocalIdTabRequested, this, [this]() {
                m_dataChannelListTable->dataChannelFormWidget()->dataChannelIdFormWidget()->setLocalIdText(
                    m_idPanel->currentNonVerboseLocalIdText());
            });

        QObject::connect(m_importButton, &QPushButton::clicked, this, &MainWindow::importDataChannelListFromFile);
    }

    void MainWindow::importDataChannelListFromFile()
    {
        const auto fileName{ QFileDialog::getOpenFileName(
            this, tr("Import Data Channel List"), QString{}, tr("JSON Files (*.json)")) };
        if (fileName.isEmpty())
        {
            return;
        }

        QFile file{ fileName };
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        {
            QMessageBox::warning(this, tr("Import failed"), tr("Could not open file: %1").arg(fileName));
            return;
        }

        QTextStream stream{ &file };
        const auto jsonText{ stream.readAll() };

        QStringList schemaErrors;
        if (const auto* schemaBlob{ dnv::vista::sdk::schemas::find("DataChannelList.schema.json") })
        {
            const auto schemaText{ schemaBlob->str() };
            const auto schemaDocument{ QJsonDocument::fromJson(
                QByteArray::fromRawData(schemaText.data(), static_cast<qsizetype>(schemaText.size()))) };
            const auto documentDocument{ QJsonDocument::fromJson(jsonText.toUtf8()) };
            if (!documentDocument.isNull())
            {
                json::JsonSchemaValidator validator{ schemaDocument.isArray() ? QJsonValue{ schemaDocument.array() }
                                                                              : QJsonValue{ schemaDocument.object() } };
                const auto validation{ validator.validate(
                    documentDocument.isArray() ? QJsonValue{ documentDocument.array() }
                                               : QJsonValue{ documentDocument.object() }) };
                for (const auto& error : validation.errors())
                {
                    schemaErrors << error.toString();
                }
            }
        }

        const auto result{ viscore::datachannel::importDataChannelList(jsonText.toStdString()) };
        if (!result.package.has_value())
        {
            QStringList fatalErrors{ schemaErrors };
            for (const auto& error : result.fatalErrors)
            {
                fatalErrors << detail::toQString(error);
            }
            m_errors->setErrors(QString::fromLatin1(ErrorSources::IMPORT), fatalErrors);
            QMessageBox::warning(
                this, tr("Import failed"), tr("The file could not be imported. See the Errors panel for details."));
            return;
        }

        m_headerForm->setHeader(result.package->package().header());
        m_dataChannelListTable->setDataChannels(result.package->dataChannelList().dataChannels());

        QStringList importErrors{ schemaErrors };
        std::vector<SkippedDataChannel> skippedForTable;
        for (const auto& skipped : result.skippedDataChannels)
        {
            importErrors << tr("DataChannel[%1] (%2): %3")
                                .arg(skipped.index)
                                .arg(detail::toQString(skipped.label), detail::toQString(skipped.reason));
            skippedForTable.push_back({ detail::toQString(skipped.label), detail::toQString(skipped.reason) });
        }
        m_errors->setErrors(QString::fromLatin1(ErrorSources::IMPORT), importErrors);
        m_dataChannelListTable->setSkippedDataChannels(skippedForTable);

        if (!result.skippedDataChannels.empty())
        {
            QMessageBox::warning(
                this,
                tr("Import completed with warnings"),
                tr("%1 Data Channel(s) could not be imported and were skipped. See the Errors panel for details.")
                    .arg(result.skippedDataChannels.size()));
        }
    }

    void MainWindow::setupTabs()
    {
        auto* hSplitter{ new QSplitter{ Qt::Horizontal } };
        hSplitter->setChildrenCollapsible(false);
        hSplitter->addWidget(m_idPanel);
        hSplitter->addWidget(m_explorer);

        auto* dataChannelListContent{ new QWidget };
        auto* dataChannelListLayout{ new QVBoxLayout{ dataChannelListContent } };
        dataChannelListLayout->addWidget(m_importButton, 0, Qt::AlignLeft);
        dataChannelListLayout->addWidget(m_headerForm);
        dataChannelListLayout->addWidget(m_dataChannelListTable);

        auto* dataChannelListScrollArea{ new QScrollArea };
        dataChannelListScrollArea->setWidget(dataChannelListContent);
        dataChannelListScrollArea->setWidgetResizable(true);

        auto* dataChannelListSplitter{ new QSplitter{ Qt::Horizontal } };
        dataChannelListSplitter->setChildrenCollapsible(false);
        dataChannelListSplitter->addWidget(dataChannelListScrollArea);
        dataChannelListSplitter->addWidget(m_jsonPreview);
        dataChannelListSplitter->setStretchFactor(0, 2);
        dataChannelListSplitter->setStretchFactor(1, 1);

        auto* tabs{ new QTabWidget{ this } };
        tabs->addTab(hSplitter, tr("Local/Universal ID"));
        tabs->addTab(dataChannelListSplitter, tr("Data Channel List"));

        const QList<QStringList> errorSourcesByTab{ { QString::fromLatin1(ErrorSources::PARSE),
                                                      QString::fromLatin1(ErrorSources::LOCAL_ID),
                                                      QString::fromLatin1(ErrorSources::UNIVERSAL_ID) },
                                                    { QString::fromLatin1(ErrorSources::HEADER),
                                                      QString::fromLatin1(ErrorSources::DATA_CHANNEL),
                                                      QString::fromLatin1(ErrorSources::IMPORT) } };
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
