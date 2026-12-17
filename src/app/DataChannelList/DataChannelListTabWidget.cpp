#include "DataChannelListTabWidget.h"

#include "app/detail/QStringUtils.h"
#include "app/shared/ErrorsPanel.h"
#include "app/shared/ErrorSources.h"
#include "app/Id/IdPanel.h"
#include "app/json/JsonSchemaValidator.h"
#include "DataChannelFormWidget.h"
#include "DataChannelIdFormWidget.h"
#include "DataChannelListTableWidget.h"
#include "HeaderFormWidget.h"
#include "JsonPreviewWidget.h"

#include <viscore/transport/datachannel/Import.h>

#include <dnv/vista/sdk/transport/serialization/json/datachannel/Extensions.h>

#include <SchemasRegistry.h>

#include <QFile>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QSplitter>
#include <QTextStream>
#include <QVBoxLayout>

namespace qvistools
{
    DataChannelListTabWidget::DataChannelListTabWidget(IdPanel* idPanel, ErrorsPanel* errors, QWidget* parent)
        : QWidget{ parent },
          m_idPanel{ idPanel },
          m_errors{ errors },
          m_headerForm{ new HeaderFormWidget{ this } },
          m_dataChannelListTable{ new DataChannelListTableWidget{ this } },
          m_jsonPreview{ new JsonPreviewWidget{ this } },
          m_importButton{ new QPushButton{ tr("Import..."), this } },
          m_clearButton{ new QPushButton{ tr("Clear"), this } }
    {
        setupLayout();
        setupConnections();
    }

    void DataChannelListTabWidget::setupLayout()
    {
        auto* buttonsRow{ new QHBoxLayout };
        buttonsRow->addWidget(m_importButton);
        buttonsRow->addWidget(m_clearButton);
        buttonsRow->addStretch(1);

        auto* dataChannelListContent{ new QWidget };
        auto* dataChannelListLayout{ new QVBoxLayout{ dataChannelListContent } };
        dataChannelListLayout->addLayout(buttonsRow);
        dataChannelListLayout->addWidget(m_headerForm);
        dataChannelListLayout->addWidget(m_dataChannelListTable);

        auto* dataChannelListScrollArea{ new QScrollArea };
        dataChannelListScrollArea->setWidget(dataChannelListContent);
        dataChannelListScrollArea->setWidgetResizable(true);

        auto* splitter{ new QSplitter{ Qt::Horizontal } };
        splitter->setChildrenCollapsible(false);
        splitter->addWidget(dataChannelListScrollArea);
        splitter->addWidget(m_jsonPreview);
        splitter->setStretchFactor(0, 2);
        splitter->setStretchFactor(1, 1);

        auto* layout{ new QVBoxLayout{ this } };
        layout->addWidget(splitter);
    }

    void DataChannelListTabWidget::setupConnections()
    {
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
        QObject::connect(
            m_headerForm,
            &HeaderFormWidget::headerChanged,
            this,
            &DataChannelListTabWidget::clearImportErrorsIfNotImporting);
        QObject::connect(
            m_headerForm, &HeaderFormWidget::headerChanged, this, &DataChannelListTabWidget::headerChanged);

        QObject::connect(m_dataChannelListTable, &DataChannelListTableWidget::dataChannelsChanged, this, [this]() {
            m_jsonPreview->setDataChannels(m_dataChannelListTable->dataChannels());
            emit dataChannelsChanged(m_dataChannelListTable->dataChannels());
        });
        QObject::connect(
            m_dataChannelListTable,
            &DataChannelListTableWidget::dataChannelsChanged,
            this,
            &DataChannelListTabWidget::clearImportErrorsIfNotImporting);

        QObject::connect(
            m_dataChannelListTable, &DataChannelListTableWidget::copyFromLocalIdTabRequested, this, [this]() {
                m_dataChannelListTable->dataChannelFormWidget()->dataChannelIdFormWidget()->setLocalIdText(
                    m_idPanel->currentNonVerboseLocalIdText());
            });

        QObject::connect(
            m_importButton, &QPushButton::clicked, this, &DataChannelListTabWidget::importDataChannelListFromFile);

        QObject::connect(m_clearButton, &QPushButton::clicked, this, &DataChannelListTabWidget::clearAll);
    }

    void DataChannelListTabWidget::importDataChannelListFromFile()
    {
        const auto fileName{ QFileDialog::getOpenFileName(
            this, tr("Import Data Channel List"), QString{}, tr("JSON Files (*.json)")) };
        if (fileName.isEmpty())
        {
            return;
        }

        clearAll();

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
            if (schemaDocument.isNull())
            {
                schemaErrors << tr(
                    "Internal error: the embedded Data Channel List schema is malformed. "
                    "Validation was skipped.");
            }
            else
            {
                const auto documentDocument{ QJsonDocument::fromJson(jsonText.toUtf8()) };
                if (!documentDocument.isNull())
                {
                    json::JsonSchemaValidator validator{ schemaDocument.isArray()
                                                             ? QJsonValue{ schemaDocument.array() }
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
        }
        else
        {
            schemaErrors << tr(
                "Internal error: the embedded Data Channel List schema could not be found. "
                "Validation was skipped.");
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

        m_isImporting = true;
        m_headerForm->setHeader(result.package->package().header());
        m_dataChannelListTable->setDataChannels(result.package->dataChannelList().dataChannels());
        m_isImporting = false;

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

    void DataChannelListTabWidget::clearImportErrorsIfNotImporting()
    {
        if (m_isImporting)
        {
            return;
        }
        m_errors->setErrors(QString::fromLatin1(ErrorSources::IMPORT), {});
    }

    void DataChannelListTabWidget::clearAll()
    {
        m_isImporting = true;
        m_headerForm->clear();
        m_dataChannelListTable->clear();
        m_isImporting = false;

        m_errors->setErrors(QString::fromLatin1(ErrorSources::HEADER), {});
        m_errors->setErrors(QString::fromLatin1(ErrorSources::DATA_CHANNEL), {});
        m_errors->setErrors(QString::fromLatin1(ErrorSources::IMPORT), {});
    }
} // namespace qvistools
