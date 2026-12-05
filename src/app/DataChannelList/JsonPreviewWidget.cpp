#include "JsonPreviewWidget.h"

#include "JsonSyntaxHighlighter.h"

#include <dnv/vista/sdk/transport/serialization/json/datachannel/Extensions.h>

#include <QFile>
#include <QFileDialog>
#include <QFont>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTextStream>
#include <QVBoxLayout>

namespace qvistools
{
    namespace jdc = dnv::vista::sdk::transport::serialization::json::datachannel;

    JsonPreviewWidget::JsonPreviewWidget(QWidget* parent)
        : QGroupBox{ tr("JSON Preview"), parent },
          m_textEdit{ new QPlainTextEdit{ this } },
          m_exportButton{ new QPushButton{ tr("Export..."), this } },
          m_highlighter{ new JsonSyntaxHighlighter{ m_textEdit->document() } }
    {
        m_textEdit->setReadOnly(true);
        m_textEdit->setLineWrapMode(QPlainTextEdit::NoWrap);
        m_textEdit->setStyleSheet(
            QStringLiteral("QPlainTextEdit { background-color: #011627; color: #d6deeb; }"
                           "QScrollBar:vertical { background: #011627; width: 14px; margin: 0px; }"
                           "QScrollBar::handle:vertical { background: #4a5a6a; min-height: 20px; border-radius: 4px; }"
                           "QScrollBar::handle:vertical:hover { background: #6a7a8a; }"
                           "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0px; }"
                           "QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: none; }"
                           "QScrollBar:horizontal { background: #011627; height: 14px; margin: 0px; }"
                           "QScrollBar::handle:horizontal { background: #4a5a6a; min-width: 20px; border-radius: 4px; }"
                           "QScrollBar::handle:horizontal:hover { background: #6a7a8a; }"
                           "QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0px; }"
                           "QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal { background: none; }"));
        m_textEdit->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        m_textEdit->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);

        QFont font{ QStringLiteral("Consolas") };
        font.setStyleHint(QFont::Monospace);
        m_textEdit->setFont(font);

        auto* toolbarLayout{ new QHBoxLayout };
        toolbarLayout->addStretch();
        toolbarLayout->addWidget(m_exportButton);

        auto* layout{ new QVBoxLayout{ this } };
        layout->addLayout(toolbarLayout);
        layout->addWidget(m_textEdit);

        QObject::connect(m_exportButton, &QPushButton::clicked, this, &JsonPreviewWidget::exportToFile);

        refresh();
    }

    void JsonPreviewWidget::setHeader(const std::optional<dnv::vista::sdk::transport::datachannel::Header>& header)
    {
        m_header = header;
        refresh();
    }

    void JsonPreviewWidget::setDataChannels(
        const std::vector<dnv::vista::sdk::transport::datachannel::DataChannel>& dataChannels)
    {
        m_dataChannels = dataChannels;
        refresh();
    }

    void JsonPreviewWidget::refresh()
    {
        if (!m_header.has_value())
        {
            m_textEdit->setPlainText(tr("// Fill in the Header to preview the JSON"));
            return;
        }

        try
        {
            using dnv::vista::sdk::transport::datachannel::DataChannelList;
            using dnv::vista::sdk::transport::datachannel::DataChannelListPackage;
            using dnv::vista::sdk::transport::datachannel::Package;

            DataChannelList dataChannelList{ m_dataChannels };
            Package package{ *m_header, std::move(dataChannelList) };
            DataChannelListPackage domain{ std::move(package) };

            const auto json{ jdc::toJsonString(domain, /*prettyPrint=*/true) };
            m_textEdit->setPlainText(QString::fromStdString(json));
        }
        catch (const std::exception& e)
        {
            m_textEdit->setPlainText(tr("// Failed to build preview: %1").arg(QString::fromUtf8(e.what())));
        }
    }

    void JsonPreviewWidget::exportToFile()
    {
        const auto fileName{ QFileDialog::getSaveFileName(
            this, tr("Export Data Channel List"), QStringLiteral("DataChannelList.json"), tr("JSON Files (*.json)")) };
        if (fileName.isEmpty())
        {
            return;
        }

        QFile file{ fileName };
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        {
            QMessageBox::warning(this, tr("Export failed"), tr("Could not open file for writing: %1").arg(fileName));
            return;
        }

        QTextStream stream{ &file };
        stream << m_textEdit->toPlainText();
    }
} // namespace qvistools
