#include "DataChannelIdFormWidget.h"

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
        rebuildDataChannelId();
    }

    void DataChannelIdFormWidget::clear()
    {
        m_localIdEdit->clear();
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

        auto* grid{ new QGridLayout };
        grid->addWidget(new QLabel{ tr("LocalID") }, 0, 0);
        grid->addWidget(m_localIdEdit, 0, 1);
        grid->addWidget(m_copyFromLocalIdTabButton, 0, 2);

        grid->addWidget(new QLabel{ tr("ShortID") }, 1, 0);
        grid->addWidget(m_shortIdEdit, 1, 1);

        grid->setColumnStretch(1, 1);

        auto* layout{ new QVBoxLayout{ this } };
        layout->addLayout(grid);
        layout->addWidget(setupNameObjectGroup());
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

    void DataChannelIdFormWidget::setupConnections()
    {
        QObject::connect(m_localIdEdit, &QLineEdit::textChanged, this, [this](const QString& text) {
            m_localIdText = text.isEmpty() ? std::nullopt : std::make_optional(text.toStdString());
            rebuildDataChannelId();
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
            m_customNameObjectsEditor, &CustomFieldsEditor::errorsChanged, this, [this](const QStringList&) {
                rebuildDataChannelId();
            });
    }

    void DataChannelIdFormWidget::rebuildDataChannelId()
    {
        if (!m_localIdText.has_value())
        {
            m_dataChannelId = std::nullopt;
            emit dataChannelIdChanged(m_dataChannelId);
            emit errorsChanged({});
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

        m_dataChannelId = result.dataChannelId;
        emit dataChannelIdChanged(m_dataChannelId);

        QStringList lines;
        for (const auto& error : result.errors)
        {
            lines << detail::toQString(error.message);
        }
        emit errorsChanged(lines);
    }
} // namespace qvistools
