#pragma once

#include <QGroupBox>
#include <QStringList>

#include <map>

class QPlainTextEdit;

namespace qvistools
{
    class ErrorsPanel final : public QGroupBox
    {
        Q_OBJECT

    public:
        explicit ErrorsPanel(QWidget* parent = nullptr);

        void setErrors(const QString& source, const QStringList& errors);
        void setVisibleSources(const QStringList& sources);

    private:
        void refresh();

        QPlainTextEdit* m_errorsEdit;
        std::map<QString, QStringList> m_errorsBySource;
        QStringList m_visibleSources;
    };
} // namespace qvistools
