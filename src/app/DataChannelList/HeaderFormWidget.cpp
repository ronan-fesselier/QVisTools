#include "HeaderFormWidget.h"

#include "app/detail/QStringUtils.h"
#include "app/detail/QWidgetUtils.h"
#include "app/shared/CustomFieldsEditor.h"

#include <viscore/transport/datachannel/Header.h>

#include <QCheckBox>
#include <QDateTime>
#include <QDateTimeEdit>
#include <QFormLayout>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QSignalBlocker>
#include <QTimeZone>
#include <QToolButton>
#include <QVBoxLayout>

namespace qvistools
{
    namespace
    {
        using detail::setFixedWidthToContent;

        QDateTimeEdit* makeTimestampEdit(QWidget* parent)
        {
            auto* edit{ new QDateTimeEdit{ QDateTime::currentDateTimeUtc(), parent } };
            edit->setDisplayFormat(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
            edit->setCalendarPopup(true);
            edit->setTimeZone(QTimeZone::UTC);
            edit->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
            return edit;
        }

        std::string toIso8601(const QDateTimeEdit* edit)
        {
            return edit->dateTime().toUTC().toString(Qt::ISODate).toStdString();
        }
    } // namespace

    HeaderFormWidget::HeaderFormWidget(QWidget* parent)
        : QGroupBox{ tr("Header"), parent },
          m_shipIdEdit{ new QLineEdit{ this } },
          m_configurationIdEdit{ new QLineEdit{ this } },
          m_configurationVersionCheckBox{ new QCheckBox{ this } },
          m_configurationVersionEdit{ new QLineEdit{ this } },
          m_configurationTimeStampEdit{ makeTimestampEdit(this) },
          m_configurationTimeStampNowButton{ new QToolButton{ this } },
          m_versionInformationBox{ new QGroupBox{ tr("VersionInformation structure"), this } },
          m_namingRuleEdit{ new QLineEdit{ m_versionInformationBox } },
          m_namingSchemeVersionEdit{ new QLineEdit{ m_versionInformationBox } },
          m_referenceUrlEdit{ new QLineEdit{ m_versionInformationBox } },
          m_authorBox{ new QGroupBox{ tr("Author"), this } },
          m_authorEdit{ new QLineEdit{ m_authorBox } },
          m_dateCreatedBox{ new QGroupBox{ tr("DateCreated"), this } },
          m_dateCreatedEdit{ makeTimestampEdit(m_dateCreatedBox) },
          m_dateCreatedNowButton{ new QToolButton{ m_dateCreatedBox } },
          m_customHeadersEditor{ new CustomFieldsEditor{ tr("CustomHeaders"), this } }
    {
        for (auto* nowButton : { m_configurationTimeStampNowButton, m_dateCreatedNowButton })
        {
            nowButton->setIcon(QIcon{ ":/icons/stopwatch.png" });
            nowButton->setAutoRaise(true);
            nowButton->setToolButtonStyle(Qt::ToolButtonIconOnly);
            nowButton->setIconSize({ 16, 16 });
            nowButton->setFixedSize(24, 24);
        }

        setupLayout();
        setupConnections();
        rebuildHeader();
    }

    const std::optional<dnv::vista::sdk::transport::datachannel::Header>& HeaderFormWidget::header() const noexcept
    {
        return m_header;
    }

    void HeaderFormWidget::setHeader(const dnv::vista::sdk::transport::datachannel::Header& header)
    {
        const QSignalBlocker shipIdBlocker{ m_shipIdEdit };
        const QSignalBlocker configurationIdBlocker{ m_configurationIdEdit };
        const QSignalBlocker configurationVersionCheckBoxBlocker{ m_configurationVersionCheckBox };
        const QSignalBlocker configurationVersionEditBlocker{ m_configurationVersionEdit };
        const QSignalBlocker configurationTimeStampEditBlocker{ m_configurationTimeStampEdit };
        const QSignalBlocker versionInformationBoxBlocker{ m_versionInformationBox };
        const QSignalBlocker authorBoxBlocker{ m_authorBox };
        const QSignalBlocker authorEditBlocker{ m_authorEdit };
        const QSignalBlocker dateCreatedBoxBlocker{ m_dateCreatedBox };
        const QSignalBlocker dateCreatedEditBlocker{ m_dateCreatedEdit };

        m_shipIdEdit->setText(detail::toQString(header.shipId().toString()));
        m_configurationIdEdit->setText(detail::toQString(header.dataChannelListId().id()));

        const auto hasVersion{ header.dataChannelListId().version().has_value() };
        m_configurationVersionCheckBox->setChecked(hasVersion);
        m_configurationVersionEdit->setEnabled(hasVersion);
        m_configurationVersionEdit->setText(
            hasVersion ? detail::toQString(*header.dataChannelListId().version()) : QString{});

        m_configurationTimeStampEdit->setDateTime(
            QDateTime::fromString(
                detail::toQString(header.dataChannelListId().timeStamp().toString()), Qt::ISODateWithMs)
                .toUTC());

        m_versionInformationBox->setChecked(header.versionInformation().has_value());

        const auto hasAuthor{ header.author().has_value() };
        m_authorBox->setChecked(hasAuthor);
        m_authorEdit->setText(hasAuthor ? detail::toQString(*header.author()) : QString{});

        const auto hasDateCreated{ header.dateCreated().has_value() };
        m_dateCreatedBox->setChecked(hasDateCreated);
        if (hasDateCreated)
        {
            m_dateCreatedEdit->setDateTime(
                QDateTime::fromString(detail::toQString(header.dateCreated()->toString()), Qt::ISODateWithMs).toUTC());
        }
        else
        {
            m_dateCreatedEdit->setDateTime(QDateTime::currentDateTimeUtc());
        }

        m_customHeadersEditor->setCustomFields(header.customHeaders());

        rebuildHeader();
    }

    void HeaderFormWidget::clear()
    {
        const QSignalBlocker shipIdBlocker{ m_shipIdEdit };
        const QSignalBlocker configurationIdBlocker{ m_configurationIdEdit };
        const QSignalBlocker configurationVersionCheckBoxBlocker{ m_configurationVersionCheckBox };
        const QSignalBlocker configurationVersionEditBlocker{ m_configurationVersionEdit };
        const QSignalBlocker configurationTimeStampEditBlocker{ m_configurationTimeStampEdit };
        const QSignalBlocker versionInformationBoxBlocker{ m_versionInformationBox };
        const QSignalBlocker authorBoxBlocker{ m_authorBox };
        const QSignalBlocker authorEditBlocker{ m_authorEdit };
        const QSignalBlocker dateCreatedBoxBlocker{ m_dateCreatedBox };
        const QSignalBlocker dateCreatedEditBlocker{ m_dateCreatedEdit };

        m_shipIdEdit->clear();
        m_configurationIdEdit->clear();

        m_configurationVersionCheckBox->setChecked(false);
        m_configurationVersionEdit->setEnabled(false);
        m_configurationVersionEdit->clear();

        m_configurationTimeStampEdit->setDateTime(QDateTime::currentDateTimeUtc());

        m_versionInformationBox->setChecked(false);

        m_authorBox->setChecked(false);
        m_authorEdit->clear();

        m_dateCreatedBox->setChecked(false);
        m_dateCreatedEdit->setDateTime(QDateTime::currentDateTimeUtc());

        m_customHeadersEditor->clear();
        m_customHeadersErrors.clear();

        rebuildHeader();
    }

    void HeaderFormWidget::setupLayout()
    {
        auto* form{ new QFormLayout };
        form->addRow(tr("ShipID"), setupShipIdField());
        form->addRow(setupConfigurationReferenceGroup());
        form->addRow(setupVersionInformationGroup());
        form->addRow(setupAuthorGroup());
        form->addRow(setupDateCreatedGroup());
        form->addRow(setupCustomHeadersGroup());

        auto* layout{ new QVBoxLayout{ this } };
        layout->addLayout(form);
    }

    void HeaderFormWidget::setupConnections()
    {
        QObject::connect(m_shipIdEdit, &QLineEdit::textChanged, this, &HeaderFormWidget::rebuildHeader);
        QObject::connect(m_configurationIdEdit, &QLineEdit::textChanged, this, &HeaderFormWidget::rebuildHeader);

        QObject::connect(m_configurationVersionCheckBox, &QCheckBox::toggled, this, [this](bool checked) {
            m_configurationVersionEdit->setEnabled(checked);
            rebuildHeader();
        });
        QObject::connect(m_configurationVersionEdit, &QLineEdit::textChanged, this, &HeaderFormWidget::rebuildHeader);

        QObject::connect(
            m_configurationTimeStampEdit, &QDateTimeEdit::dateTimeChanged, this, &HeaderFormWidget::rebuildHeader);
        QObject::connect(m_configurationTimeStampNowButton, &QToolButton::clicked, this, [this]() {
            m_configurationTimeStampEdit->setDateTime(QDateTime::currentDateTimeUtc());
        });

        QObject::connect(m_versionInformationBox, &QGroupBox::toggled, this, &HeaderFormWidget::rebuildHeader);

        QObject::connect(m_authorBox, &QGroupBox::toggled, this, &HeaderFormWidget::rebuildHeader);
        QObject::connect(m_authorEdit, &QLineEdit::textChanged, this, &HeaderFormWidget::rebuildHeader);

        QObject::connect(m_dateCreatedBox, &QGroupBox::toggled, this, [this](bool checked) {
            if (checked)
            {
                m_dateCreatedEdit->setDateTime(QDateTime::currentDateTimeUtc());
            }
            rebuildHeader();
        });
        QObject::connect(m_dateCreatedEdit, &QDateTimeEdit::dateTimeChanged, this, &HeaderFormWidget::rebuildHeader);
        QObject::connect(m_dateCreatedNowButton, &QToolButton::clicked, this, [this]() {
            m_dateCreatedEdit->setDateTime(QDateTime::currentDateTimeUtc());
        });

        QObject::connect(
            m_customHeadersEditor, &CustomFieldsEditor::errorsChanged, this, [this](const QStringList& errors) {
                m_customHeadersErrors = errors;
                rebuildHeader();
            });
    }

    void HeaderFormWidget::rebuildHeader()
    {
        viscore::datachannel::HeaderFields fields{ .shipId = m_shipIdEdit->text().toStdString(),
                                                   .configurationId = m_configurationIdEdit->text().toStdString(),
                                                   .configurationVersion = std::nullopt,
                                                   .configurationTimeStamp = toIso8601(m_configurationTimeStampEdit),
                                                   .versionInformation = std::nullopt,
                                                   .author = std::nullopt,
                                                   .dateCreated = std::nullopt,
                                                   .customHeaders = std::nullopt };

        if (m_configurationVersionCheckBox->isChecked())
        {
            fields.configurationVersion = m_configurationVersionEdit->text().toStdString();
        }

        if (m_authorBox->isChecked())
        {
            fields.author = m_authorEdit->text().toStdString();
        }

        if (m_versionInformationBox->isChecked())
        {
            fields.versionInformation = viscore::datachannel::HeaderVersionInformation{
                .namingRule = m_namingRuleEdit->text().toStdString(),
                .namingSchemeVersion = m_namingSchemeVersionEdit->text().toStdString(),
                .referenceUrl = m_referenceUrlEdit->text().toStdString()
            };
        }

        if (m_dateCreatedBox->isChecked())
        {
            fields.dateCreated = toIso8601(m_dateCreatedEdit);
        }

        fields.customHeaders = m_customHeadersEditor->customFields();

        const auto result{ viscore::datachannel::buildHeader(fields) };

        m_header = m_customHeadersErrors.isEmpty() ? result.header : std::nullopt;
        emit headerChanged(m_header);

        QStringList lines;
        for (const auto& error : result.errors)
        {
            lines << detail::toQString(error.message);
        }
        lines << m_customHeadersErrors;
        emit errorsChanged(lines);
    }

    QWidget* HeaderFormWidget::setupShipIdField()
    {
        m_shipIdEdit->setPlaceholderText(tr("IMO1234567"));
        m_shipIdEdit->setToolTip(tr("ShipID (ISO 19848 Table 10)"));
        setFixedWidthToContent(m_shipIdEdit, QStringLiteral("AAAA.BBBB.CCCC.DDDD"));

        return m_shipIdEdit;
    }

    QGroupBox* HeaderFormWidget::setupConfigurationReferenceGroup()
    {
        m_configurationIdEdit->setPlaceholderText(tr("Identifier for this Data Channel List"));
        m_configurationIdEdit->setToolTip(tr("ID (ISO 19848 Table 11)"));
        setFixedWidthToContent(m_configurationIdEdit, m_configurationIdEdit->placeholderText());

        m_configurationVersionCheckBox->setToolTip(tr("Version (ISO 19848 Table 11)"));

        m_configurationVersionEdit->setPlaceholderText(tr("e.g. 1.0"));
        m_configurationVersionEdit->setToolTip(m_configurationVersionCheckBox->toolTip());
        m_configurationVersionEdit->setEnabled(false);
        setFixedWidthToContent(m_configurationVersionEdit, QStringLiteral("AAAA.BBBB.CCCC.DDDD"));

        m_configurationTimeStampEdit->setToolTip(tr("TimeStamp (ISO 19848 Table 11)"));

        auto* box{ new QGroupBox{ tr("ConfigurationReference structure"), this } };
        auto* grid{ new QGridLayout{ box } };

        int row{ 0 };
        grid->addWidget(new QLabel{ tr("ID") }, row, 0);
        grid->addWidget(m_configurationIdEdit, row, 2);
        ++row;

        grid->addWidget(new QLabel{ tr("Version") }, row, 0);
        grid->addWidget(m_configurationVersionCheckBox, row, 1);
        grid->addWidget(m_configurationVersionEdit, row, 2);
        ++row;

        auto* timeStampRow{ new QHBoxLayout };
        timeStampRow->addWidget(m_configurationTimeStampEdit);
        timeStampRow->addWidget(m_configurationTimeStampNowButton);
        timeStampRow->addStretch(1);

        grid->addWidget(new QLabel{ tr("TimeStamp") }, row, 0);
        grid->addLayout(timeStampRow, row, 2);

        grid->setColumnStretch(4, 1);

        return box;
    }

    QGroupBox* HeaderFormWidget::setupVersionInformationGroup()
    {
        m_versionInformationBox->setCheckable(true);
        m_versionInformationBox->setChecked(false);
        m_versionInformationBox->setToolTip(tr("VersionInformation (ISO 19848 Table 10, Table 12)"));

        m_namingRuleEdit->setText(QStringLiteral("dnv"));
        m_namingRuleEdit->setReadOnly(true);
        m_namingRuleEdit->setToolTip(tr("NamingRule (ISO 19848 Table 12), fixed by the DNV Vista SDK"));

        m_namingSchemeVersionEdit->setText(QStringLiteral("v2"));
        m_namingSchemeVersionEdit->setReadOnly(true);
        m_namingSchemeVersionEdit->setToolTip(
            tr("NamingSchemeVersion (ISO 19848 Table 12), fixed by the DNV Vista SDK"));

        m_referenceUrlEdit->setText(QStringLiteral("https://docs.vista.dnv.com"));
        m_referenceUrlEdit->setReadOnly(true);
        m_referenceUrlEdit->setToolTip(tr("ReferenceURL (ISO 19848 Table 12)"));

        const auto& widestText{ m_referenceUrlEdit->text() };
        setFixedWidthToContent(m_namingRuleEdit, widestText);
        setFixedWidthToContent(m_namingSchemeVersionEdit, widestText);
        setFixedWidthToContent(m_referenceUrlEdit, widestText);

        auto* form{ new QFormLayout{ m_versionInformationBox } };
        form->addRow(tr("NamingRule"), m_namingRuleEdit);
        form->addRow(tr("NamingSchemeVersion"), m_namingSchemeVersionEdit);
        form->addRow(tr("ReferenceURL"), m_referenceUrlEdit);

        return m_versionInformationBox;
    }

    QGroupBox* HeaderFormWidget::setupAuthorGroup()
    {
        m_authorBox->setCheckable(true);
        m_authorBox->setChecked(false);
        m_authorBox->setToolTip(tr("Author (ISO 19848 Table 10)"));

        m_authorEdit->setPlaceholderText(tr("Name of the author"));
        m_authorEdit->setToolTip(m_authorBox->toolTip());

        auto* layout{ new QVBoxLayout{ m_authorBox } };
        layout->addWidget(m_authorEdit);

        return m_authorBox;
    }

    QGroupBox* HeaderFormWidget::setupDateCreatedGroup()
    {
        m_dateCreatedBox->setCheckable(true);
        m_dateCreatedBox->setChecked(false);
        m_dateCreatedBox->setToolTip(tr("DateCreated (ISO 19848 Table 10)"));

        auto* layout{ new QHBoxLayout{ m_dateCreatedBox } };
        layout->addWidget(m_dateCreatedEdit);
        layout->addWidget(m_dateCreatedNowButton);
        layout->addStretch(1);

        return m_dateCreatedBox;
    }

    CustomFieldsEditor* HeaderFormWidget::setupCustomHeadersGroup()
    {
        m_customHeadersEditor->setToolTip(tr("CustomHeaders (ISO 19848 Table 10), vendor-specific extension point"));

        return m_customHeadersEditor;
    }
} // namespace qvistools
