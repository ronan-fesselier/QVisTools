#include <app/shared/ExportFileNaming.h>

#include <doctest/doctest.h>

#include <QRegularExpression>

TEST_SUITE("ExportFileNaming")
{
    TEST_CASE("defaultExportFileName combines prefix, sanitized ship id, a timestamp, and the extension")
    {
        const auto fileName{ qvistools::ExportFileNaming::defaultExportFileName(
            QStringLiteral("PMOD"), QStringLiteral("IMO 1234567"), QStringLiteral("png")) };

        CHECK(fileName.startsWith(QStringLiteral("PMOD_IMO_1234567_")));
        CHECK(fileName.endsWith(QStringLiteral(".png")));

        static const QRegularExpression timestampPattern{ QStringLiteral("_\\d{8}_\\d{6}\\.png$") };
        CHECK(timestampPattern.match(fileName).hasMatch());
    }

    TEST_CASE("defaultExportFileName sanitizes characters outside [A-Za-z0-9._-]")
    {
        const auto fileName{ qvistools::ExportFileNaming::defaultExportFileName(
            QStringLiteral("DCL"), QStringLiteral("Ship/Name:With*Chars"), QStringLiteral("json")) };

        CHECK_FALSE(fileName.contains(QStringLiteral("/")));
        CHECK_FALSE(fileName.contains(QStringLiteral(":")));
        CHECK_FALSE(fileName.contains(QStringLiteral("*")));
        CHECK(fileName.startsWith(QStringLiteral("DCL_Ship_Name_With_Chars_")));
    }

    TEST_CASE("ensureExtension appends the extension when missing")
    {
        const auto fileName{ qvistools::ExportFileNaming::ensureExtension(
            QStringLiteral("export"), QStringLiteral("png")) };
        CHECK(fileName == QStringLiteral("export.png"));
    }

    TEST_CASE("ensureExtension does not duplicate an already-present extension, case-insensitively")
    {
        CHECK(
            qvistools::ExportFileNaming::ensureExtension(QStringLiteral("export.png"), QStringLiteral("png")) ==
            QStringLiteral("export.png"));
        CHECK(
            qvistools::ExportFileNaming::ensureExtension(QStringLiteral("export.PNG"), QStringLiteral("png")) ==
            QStringLiteral("export.PNG"));
    }
}
