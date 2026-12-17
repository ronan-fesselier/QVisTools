#pragma once

#include <dnv/vista/sdk/transport/datachannel/DataChannel.h>

#include <QGroupBox>

#include <optional>
#include <vector>

class QPlainTextEdit;
class QPushButton;

namespace qvistools
{
    class JsonSyntaxHighlighter;

    class JsonPreviewWidget final : public QGroupBox
    {
        Q_OBJECT

    public:
        explicit JsonPreviewWidget(QWidget* parent = nullptr);

    public slots:
        void setHeader(const std::optional<dnv::vista::sdk::transport::datachannel::Header>& header);
        void setDataChannels(const std::vector<dnv::vista::sdk::transport::datachannel::DataChannel>& dataChannels);

    private:
        void refresh();
        void exportToFile();

        QPlainTextEdit* m_textEdit;
        QPushButton* m_exportButton;
        JsonSyntaxHighlighter* m_highlighter;

        std::optional<dnv::vista::sdk::transport::datachannel::Header> m_header;
        std::vector<dnv::vista::sdk::transport::datachannel::DataChannel> m_dataChannels;
        bool m_isJsonValid{ false };
    };
} // namespace qvistools
