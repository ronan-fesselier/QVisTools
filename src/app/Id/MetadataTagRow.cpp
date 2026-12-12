#include "MetadataTagRow.h"

#include "app/detail/QStringUtils.h"

#include <QCompleter>
#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>

#include <algorithm>

namespace qvistools
{
    namespace
    {
        QLabel* makePrefixLabel(dnv::vista::sdk::CodebookName name, QWidget* parent)
        {
            const auto prefix{ dnv::vista::sdk::CodebookNames::toPrefix(name) };
            auto* label{ new QLabel{ QStringLiteral("/ %1 -").arg(detail::toQString(prefix)), parent } };
            label->setStyleSheet(QStringLiteral("color: palette(window-text);"));
            return label;
        }
    } // namespace

    MetadataTagRow::MetadataTagRow(
        dnv::vista::sdk::CodebookName name, const std::vector<std::string>& standardValues, QWidget* parent)
        : QWidget{ parent },
          m_name{ name },
          m_prefixLabel{ makePrefixLabel(name, this) },
          m_valueCombo{ nullptr },
          m_valueEdit{ nullptr },
          m_standardValues{ standardValues }
    {
        auto* layout{ new QHBoxLayout{ this } };
        layout->setContentsMargins(0, 0, 0, 0);
        layout->addWidget(m_prefixLabel);

        if (standardValues.empty())
        {
            m_valueEdit = new QLineEdit{ this };
            m_valueEdit->setPlaceholderText(tr("Type here to select"));
            layout->addWidget(m_valueEdit, 1);

            QObject::connect(m_valueEdit, &QLineEdit::textChanged, this, [this](const QString& text) {
                emit valueChanged(m_name, text);
            });

            return;
        }

        m_valueCombo = new QComboBox{ this };
        m_valueCombo->setEditable(true);
        m_valueCombo->setInsertPolicy(QComboBox::NoInsert);
        m_valueCombo->lineEdit()->setPlaceholderText(tr("Type here to select"));

        for (const auto& value : standardValues)
        {
            m_valueCombo->addItem(detail::toQString(value));
        }
        m_valueCombo->setCurrentIndex(-1);

        auto* completer{ new QCompleter{ m_valueCombo->model(), m_valueCombo } };
        completer->setCaseSensitivity(Qt::CaseInsensitive);
        completer->setCompletionMode(QCompleter::PopupCompletion);
        m_valueCombo->setCompleter(completer);

        layout->addWidget(m_valueCombo, 1);

        QObject::connect(m_valueCombo, &QComboBox::currentTextChanged, this, [this](const QString& text) {
            updateCustomValueStyle();
            emit valueChanged(m_name, text);
        });
    }

    QString MetadataTagRow::value() const
    {
        return m_valueCombo != nullptr ? m_valueCombo->currentText() : m_valueEdit->text();
    }

    bool MetadataTagRow::isCustomValue() const
    {
        if (m_valueCombo == nullptr)
        {
            return false;
        }

        const auto text{ m_valueCombo->currentText() };
        return !text.isEmpty() &&
               std::none_of(
                   m_standardValues.begin(), m_standardValues.end(), [&text](const std::string& standardValue) {
                       return detail::toQString(standardValue) == text;
                   });
    }

    void MetadataTagRow::setValue(const QString& value)
    {
        if (m_valueCombo != nullptr)
        {
            m_valueCombo->setCurrentText(value);
            updateCustomValueStyle();
        }
        else
        {
            m_valueEdit->setText(value);
        }
    }

    void MetadataTagRow::setValueFieldMinimumWidth(int width)
    {
        if (m_valueCombo != nullptr)
        {
            m_valueCombo->setMinimumWidth(width);
        }
        else
        {
            m_valueEdit->setMinimumWidth(width);
        }
    }

    void MetadataTagRow::setPrefixLabelFixedWidth(int width)
    {
        m_prefixLabel->setFixedWidth(width);
    }

    void MetadataTagRow::updateCustomValueStyle()
    {
        if (m_valueCombo == nullptr)
        {
            return;
        }

        const auto isCustom{ isCustomValue() };

        m_valueCombo->lineEdit()->setStyleSheet(
            isCustom ? QStringLiteral("QLineEdit { color: #b57edc; font-style: italic; }") : QString{});
        m_valueCombo->setToolTip(
            isCustom ? tr("Custom value: not part of the %1 standard codebook")
                           .arg(detail::toQString(dnv::vista::sdk::CodebookNames::toPrefix(m_name)))
                     : QString{});
    }
} // namespace qvistools
