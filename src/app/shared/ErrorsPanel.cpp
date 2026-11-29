#include "ErrorsPanel.h"

#include <QFontMetrics>
#include <QPalette>
#include <QPlainTextEdit>
#include <QSizePolicy>
#include <QVBoxLayout>

namespace qvistools
{
    namespace
    {
        constexpr int VISIBLE_ERROR_LINES{ 5 };
    } // namespace

    ErrorsPanel::ErrorsPanel(QWidget* parent)
        : QGroupBox{ tr("Errors"), parent },
          m_errorsEdit{ new QPlainTextEdit{ this } }
    {
        setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);

        m_errorsEdit->setReadOnly(true);
        m_errorsEdit->setLineWrapMode(QPlainTextEdit::WidgetWidth);

        QPalette errorPalette{ m_errorsEdit->palette() };
        errorPalette.setColor(QPalette::Text, Qt::red);
        m_errorsEdit->setPalette(errorPalette);

        m_errorsEdit->setMinimumHeight(
            QFontMetrics{ m_errorsEdit->font() }.lineSpacing() * VISIBLE_ERROR_LINES + m_errorsEdit->frameWidth() * 2);

        auto* layout{ new QVBoxLayout{ this } };
        layout->addWidget(m_errorsEdit);
    }

    void ErrorsPanel::setErrors(const QString& source, const QStringList& errors)
    {
        m_errorsBySource[source] = errors;
        refresh();
    }

    void ErrorsPanel::setVisibleSources(const QStringList& sources)
    {
        m_visibleSources = sources;
        refresh();
    }

    void ErrorsPanel::refresh()
    {
        QStringList all;
        for (const auto& source : m_visibleSources)
        {
            const auto it{ m_errorsBySource.find(source) };
            if (it == m_errorsBySource.end())
            {
                continue;
            }
            for (const auto& error : it->second)
            {
                all << QStringLiteral("[%1] %2").arg(source, error);
            }
        }
        m_errorsEdit->setPlainText(all.join(QStringLiteral("\n")));
    }
} // namespace qvistools
