#include "DataChannelIdFormWidget.h"

#include "app/detail/LocalIdHighlighting.h"
#include "app/detail/QStringUtils.h"
#include "app/detail/QWidgetUtils.h"
#include "app/shared/CustomFieldsEditor.h"

#include <viscore/transport/datachannel/DataChannelId.h>

#include <QCheckBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QUuid>
#include <QVBoxLayout>

namespace qvistools
{
    namespace
    {
        using detail::setFixedWidthToContent;
    } // namespace

    DataChannelIdFormWidget::DataChannelIdFormWidget(QWidget* parent)
        : QGroupBox{ tr("DataChannelID"), parent },
          m_localIdEdit{ new QLineEdit{ this } },
          m_copyFromLocalIdTabButton{ new QPushButton{ tr("Copy from Local ID tab"), this } },
          m_shortIdEdit{ new QLineEdit{ this } },
          m_generateShortIdButton{ new QPushButton{ tr("Generate UUID v5"), this } },
          m_nameObjectBox{ new QGroupBox{ tr("NameObject"), this } },
          m_namingRuleEdit{ new QLineEdit{ m_nameObjectBox } },
          m_customNameObjectsEditor{ new CustomFieldsEditor{ tr("CustomNameObjects"), m_nameObjectBox } }
    {
        setupLayout();
        setupConnections();
        rebuildDataChannelId();
    }

    const std::optional<dnv::vista::sdk::transport::datachannel::DataChannelId>& DataChannelIdFormWidget::
        dataChannelId() const noexcept
    {
        return m_dataChannelId;
    }

    void DataChannelIdFormWidget::setLocalIdText(const QString& localIdText)
    {
        m_localIdEdit->setText(localIdText);
        m_localIdText = localIdText.isEmpty() ? std::nullopt : std::make_optional(localIdText.toStdString());
        updateLocalIdCustomIndicator();
        rebuildDataChannelId();
    }

    void DataChannelIdFormWidget::setDataChannelId(
        const dnv::vista::sdk::transport::datachannel::DataChannelId& dataChannelId)
    {
        m_localIdEdit->setText(detail::toQString(dataChannelId.localId().toString()));
        updateLocalIdCustomIndicator();
        m_generateShortIdButton->setEnabled(true);

        m_shortIdEdit->setText(
            dataChannelId.shortId().has_value() ? detail::toQString(*dataChannelId.shortId()) : QString{});

        if (dataChannelId.nameObject().has_value())
        {
            const QSignalBlocker nameObjectBoxBlocker{ m_nameObjectBox };
            m_nameObjectBox->setChecked(true);
            m_namingRuleEdit->setText(detail::toQString(dataChannelId.nameObject()->namingRule()));
            m_customNameObjectsEditor->setCustomFields(dataChannelId.nameObject()->customNameObjects());
        }
        else
        {
            m_nameObjectBox->setChecked(false);
            m_namingRuleEdit->clear();
            m_customNameObjectsEditor->clear();
        }

        rebuildDataChannelId();
    }

    void DataChannelIdFormWidget::clear()
    {
        m_localIdEdit->clear();
        updateLocalIdCustomIndicator();
        m_generateShortIdButton->setEnabled(false);
        m_shortIdEdit->clear();
        m_nameObjectBox->setChecked(false);
        m_namingRuleEdit->clear();
        m_customNameObjectsEditor->clear();

        m_localIdText = std::nullopt;
        rebuildDataChannelId();
    }

    void DataChannelIdFormWidget::setupLayout()
    {
        m_localIdEdit->setPlaceholderText(tr("Paste an existing Local ID, or copy it from the Local ID tab"));
        m_localIdEdit->setToolTip(tr("LocalID (ISO 19848 Table 15)"));

        m_shortIdEdit->setPlaceholderText(tr("e.g. 0010"));
        m_shortIdEdit->setToolTip(tr("ShortID (ISO 19848 Table 15)"));
        setFixedWidthToContent(m_shortIdEdit, QStringLiteral("xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx"));
        m_generateShortIdButton->setToolTip(tr("Generate a UUID v5 derived from the Local ID"));
        m_generateShortIdButton->setEnabled(false);

        auto* grid{ new QGridLayout };
        grid->addWidget(new QLabel{ tr("LocalID") }, 0, 0);
        grid->addWidget(m_localIdEdit, 0, 1);
        grid->addWidget(m_copyFromLocalIdTabButton, 0, 2);

        grid->addWidget(new QLabel{ tr("ShortID") }, 1, 0);
        grid->addWidget(m_shortIdEdit, 1, 1);
        grid->addWidget(m_generateShortIdButton, 1, 2);

        grid->setColumnStretch(1, 1);

        auto* layout{ new QVBoxLayout{ this } };
        layout->addLayout(grid);
        layout->addWidget(setupNameObjectGroup());
    }

    void DataChannelIdFormWidget::setupConnections()
    {
        QObject::connect(m_localIdEdit, &QLineEdit::textChanged, this, [this](const QString& text) {
            m_localIdText = text.isEmpty() ? std::nullopt : std::make_optional(text.toStdString());
            updateLocalIdCustomIndicator();
            m_generateShortIdButton->setEnabled(!text.isEmpty());
            rebuildDataChannelId();
        });

        QObject::connect(m_generateShortIdButton, &QPushButton::clicked, this, [this]() {
            const auto uuid{ QUuid::createUuidV5(QUuid{}, m_localIdEdit->text()) };
            m_shortIdEdit->setText(uuid.toString(QUuid::WithoutBraces));
        });

        QObject::connect(
            m_copyFromLocalIdTabButton,
            &QPushButton::clicked,
            this,
            &DataChannelIdFormWidget::copyFromLocalIdTabRequested);

        QObject::connect(m_shortIdEdit, &QLineEdit::textChanged, this, &DataChannelIdFormWidget::rebuildDataChannelId);

        QObject::connect(m_nameObjectBox, &QGroupBox::toggled, this, &DataChannelIdFormWidget::rebuildDataChannelId);
        QObject::connect(
            m_namingRuleEdit, &QLineEdit::textChanged, this, &DataChannelIdFormWidget::rebuildDataChannelId);
        QObject::connect(
            m_customNameObjectsEditor, &CustomFieldsEditor::errorsChanged, this, [this](const QStringList& errors) {
                m_customNameObjectsErrors = errors;
                rebuildDataChannelId();
            });
    }

    void DataChannelIdFormWidget::rebuildDataChannelId()
    {
        if (!m_localIdText.has_value())
        {
            m_dataChannelId = std::nullopt;
            emit dataChannelIdChanged(m_dataChannelId);
            emit errorsChanged(m_customNameObjectsErrors);
            return;
        }

        viscore::datachannel::DataChannelIdFields fields{ .localId = *m_localIdText,
                                                          .shortId = m_shortIdEdit->text().toStdString(),
                                                          .nameObject = std::nullopt };

        if (m_nameObjectBox->isChecked())
        {
            fields.nameObject =
                viscore::datachannel::NameObjectFields{ .namingRule = m_namingRuleEdit->text().toStdString(),
                                                        .customNameObjects =
                                                            m_customNameObjectsEditor->customFields() };
        }

        const auto result{ viscore::datachannel::buildDataChannelId(fields) };

        m_dataChannelId = m_customNameObjectsErrors.isEmpty() ? result.dataChannelId : std::nullopt;
        emit dataChannelIdChanged(m_dataChannelId);

        QStringList lines;
        for (const auto& error : result.errors)
        {
            lines << detail::toQString(error.message);
        }
        lines << m_customNameObjectsErrors;
        emit errorsChanged(lines);
    }

    void DataChannelIdFormWidget::updateLocalIdCustomIndicator()
    {
        const auto isCustom{ detail::containsCustomMetadataTags(m_localIdEdit->text()) };

        m_localIdEdit->setStyleSheet(isCustom ? QStringLiteral("QLineEdit { border: 1px solid #b57edc; }") : QString{});
        m_localIdEdit->setToolTip(
            isCustom ? tr("LocalID (ISO 19848 Table 15)\n\nThis Local ID contains one or more custom metadata tags")
                     : tr("LocalID (ISO 19848 Table 15)"));
    }

    QGroupBox* DataChannelIdFormWidget::setupNameObjectGroup()
    {
        m_nameObjectBox->setCheckable(true);
        m_nameObjectBox->setChecked(false);
        m_nameObjectBox->setToolTip(tr("NameObject (ISO 19848 Table 15, Table 22)"));

        m_namingRuleEdit->setPlaceholderText(tr("dnv-v2"));
        m_namingRuleEdit->setToolTip(tr("NamingRule (ISO 19848 Table 22)"));
        setFixedWidthToContent(m_namingRuleEdit, QStringLiteral("dnv-v2.0.0"));

        auto* form{ new QFormLayout };
        form->addRow(tr("NamingRule"), m_namingRuleEdit);

        auto* layout{ new QVBoxLayout{ m_nameObjectBox } };
        layout->addLayout(form);
        layout->addWidget(m_customNameObjectsEditor);

        return m_nameObjectBox;
    }
} // namespace qvistools
