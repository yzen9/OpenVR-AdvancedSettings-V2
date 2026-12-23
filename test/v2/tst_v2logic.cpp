// Unit tests for the V2 logic that doesn't need SteamVR: frame statistics,
// performance classification, configuration checks, global profile
// validation, theme value parsing and settings backups.
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QSet>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>
#include <cmath>
#include <limits>

#include "../../src/settings/settings.h"
#include "../../src/tabcontrollers/DiagnosticsTabController.h"
#include "../../src/tabcontrollers/PerformanceTabController.h"
#include "../../src/tabcontrollers/ProfilesTabController.h"
#include "../../src/tabcontrollers/ThemeController.h"

using namespace advsettings;

namespace
{
vr::Compositor_CumulativeStats stats( uint32_t pid,
                                      uint32_t presents,
                                      uint32_t submits,
                                      uint32_t reprojected,
                                      uint32_t dropped,
                                      float appCpu,
                                      float appGpu )
{
    vr::Compositor_CumulativeStats s{};
    s.m_nPid = pid;
    s.m_nNumFramePresents = presents;
    s.m_nNumFrameSubmits = submits;
    s.m_nNumReprojectedFrames = reprojected;
    s.m_nNumDroppedFrames = dropped;
    s.m_flSumApplicationCPUTimeMS = appCpu;
    s.m_flSumApplicationGPUTimeMS = appGpu;
    return s;
}

const ProfileField& field( const char* section, const char* key )
{
    for ( const auto& f : profileFields() )
    {
        if ( QLatin1String( f.section ) == QLatin1String( section )
             && QLatin1String( f.key ) == QLatin1String( key ) )
        {
            return f;
        }
    }
    qFatal( "unknown profile field" );
}

bool hasIssue( const QVariantList& issues, const QString& action, int severity )
{
    for ( const auto& v : issues )
    {
        const auto m = v.toMap();
        if ( m.value( "action" ).toString() == action
             && m.value( "severity" ).toInt() == severity )
        {
            return true;
        }
    }
    return false;
}
} // namespace

class TestV2Logic : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_config;

private slots:
    void initTestCase()
    {
        // Settings go to a throw-away folder, never the user's real file.
        QVERIFY( m_config.isValid() );
        QSettings::setPath(
            QSettings::IniFormat, QSettings::UserScope, m_config.path() );
    }

    // ------------------------------------------------------ frame stats
    void frameStatsAverages()
    {
        const auto prev = stats( 42, 1000, 1000, 10, 2, 1000.f, 2000.f );
        const auto cur = stats( 42, 1045, 1045, 14, 3, 1270.f, 2405.f );
        const auto w = computeFrameStats( prev, cur, 0.5 );
        QVERIFY( w.valid );
        QCOMPARE( w.appFps, 90.0 );
        QCOMPARE( w.compositorFps, 90.0 );
        QVERIFY( std::abs( w.appCpuMs - 6.0 ) < 1e-3 );
        QVERIFY( std::abs( w.appGpuMs - 9.0 ) < 1e-3 );
        QCOMPARE( w.reprojectedFrames, 4u );
        QCOMPARE( w.droppedFrames, 1u );
        QVERIFY( std::abs( w.reprojectionRatio - 4.0 / 45.0 ) < 1e-9 );
    }

    void frameStatsRejectsNewApplication()
    {
        const auto prev = stats( 1, 500, 500, 0, 0, 0.f, 0.f );
        const auto cur = stats( 2, 520, 520, 0, 0, 0.f, 0.f );
        QVERIFY( !computeFrameStats( prev, cur, 0.5 ).valid );
    }

    void frameStatsRejectsCounterReset()
    {
        const auto prev = stats( 1, 500, 500, 0, 0, 0.f, 0.f );
        const auto cur = stats( 1, 10, 10, 0, 0, 0.f, 0.f );
        QVERIFY( !computeFrameStats( prev, cur, 0.5 ).valid );
        QVERIFY( !computeFrameStats( prev, prev, 0.0 ).valid );
    }

    void frameStatsIdleIsNotValid()
    {
        const auto s = stats( 1, 500, 500, 0, 0, 0.f, 0.f );
        const auto w = computeFrameStats( s, s, 0.5 );
        QVERIFY( !w.valid );
        QCOMPARE( w.appFps, 0.0 );
    }

    // --------------------------------------------------- classification
    void classifyPerformance_data()
    {
        QTest::addColumn<double>( "gpu" );
        QTest::addColumn<double>( "cpu" );
        QTest::addColumn<double>( "reprojection" );
        QTest::addColumn<bool>( "hasApp" );
        QTest::addColumn<int>( "expected" );
        QTest::newRow( "no application" ) << 20.0 << 20.0 << 0.5 << false << 0;
        QTest::newRow( "comfortable" ) << 6.0 << 4.0 << 0.0 << true << 1;
        QTest::newRow( "close to budget" ) << 10.0 << 4.0 << 0.0 << true << 2;
        QTest::newRow( "some reprojection" ) << 6.0 << 4.0 << 0.05 << true << 2;
        QTest::newRow( "over budget" ) << 12.0 << 4.0 << 0.0 << true << 3;
        QTest::newRow( "cpu bound" ) << 4.0 << 13.0 << 0.0 << true << 3;
        QTest::newRow( "heavy reprojection" ) << 6.0 << 4.0 << 0.3 << true << 3;
    }

    void classifyPerformance()
    {
        QFETCH( double, gpu );
        QFETCH( double, cpu );
        QFETCH( double, reprojection );
        QFETCH( bool, hasApp );
        QFETCH( int, expected );
        QCOMPARE( PerformanceTabController::classifyPerformance(
                      gpu, cpu, 1000.0 / 90.0, reprojection, hasApp ),
                  expected );
    }

    void classifyWithoutBudgetIsIdle()
    {
        QCOMPARE( PerformanceTabController::classifyPerformance(
                      5.0, 5.0, 0.0, 0.0, true ),
                  0 );
    }

    void presetsStayInSupportedRange()
    {
        for ( const char* id : { "performance", "balanced", "quality" } )
        {
            const auto* p = PerformanceTabController::findPreset( id );
            QVERIFY( p );
            QVERIFY( p->superSampling
                     >= PerformanceTabController::k_minSuperSampling );
            QVERIFY( p->superSampling
                     <= PerformanceTabController::k_maxSuperSampling );
        }
        QVERIFY( !PerformanceTabController::findPreset( "turbo" ) );
        QVERIFY( !PerformanceTabController::findPreset( "" ) );
    }

    // ---------------------------------------------------- config checks
    void healthyConfigurationHasNoIssues()
    {
        ConfigCheckInput in;
        QVERIFY( runConfigChecks( in ).isEmpty() );
    }

    void missingHeadsetIsAnError()
    {
        ConfigCheckInput in;
        in.hmdConnected = false;
        const auto issues = runConfigChecks( in );
        QCOMPARE( issues.size(), 1 );
        QCOMPARE( issues.first().toMap().value( "severity" ).toInt(), 2 );
    }

    void supersamplingOutOfRangeIsFlagged()
    {
        ConfigCheckInput in;
        in.superSampleOverride = true;
        in.superSampling = 3.0;
        QVERIFY( hasIssue( runConfigChecks( in ), "performance", 1 ) );
        in.superSampling = 0.3;
        QVERIFY( hasIssue( runConfigChecks( in ), "performance", 1 ) );
        in.superSampling = std::numeric_limits<double>::quiet_NaN();
        QVERIFY( hasIssue( runConfigChecks( in ), "performance", 1 ) );
        // Only checked when the manual override is on.
        in.superSampleOverride = false;
        QVERIFY( runConfigChecks( in ).isEmpty() );
    }

    void lowBatteryAndPendingRefreshRate()
    {
        ConfigCheckInput in;
        in.lowestBattery = 0.1;
        in.lowestBatteryDevice = "Left controller";
        in.refreshRateKnown = true;
        in.refreshRate = 90.0;
        in.preferredRefreshRate = 120.0;
        const auto issues = runConfigChecks( in );
        QCOMPARE( issues.size(), 2 );
        QVERIFY( hasIssue( issues, "performance", 0 ) );
        // A battery that doesn't report its level (-1) is not "low".
        in.lowestBattery = -1.0;
        in.preferredRefreshRate = 90.0;
        QVERIFY( runConfigChecks( in ).isEmpty() );
    }

    void uncleanShutdownSuggestsSafeMode()
    {
        ConfigCheckInput in;
        in.previousShutdownSafe = false;
        QVERIFY( hasIssue( runConfigChecks( in ), "safeMode", 1 ) );
    }

    // ------------------------------------------------- profile values
    void sanitizeValueClampsNumbers()
    {
        const auto& ss = field( "performance", "superSampling" );
        QCOMPARE( sanitizeProfileValue( ss, 99.0 ).toDouble(), ss.max );
        QCOMPARE( sanitizeProfileValue( ss, -1.0 ).toDouble(), ss.min );
        QCOMPARE( sanitizeProfileValue( ss, 1.25 ).toDouble(), 1.25 );
        QVERIFY(
            !sanitizeProfileValue( ss, std::numeric_limits<double>::infinity() )
                 .isValid() );
        QVERIFY( !sanitizeProfileValue( ss, QString( "abc" ) ).isValid() );
    }

    void sanitizeValueRoundsIntegers()
    {
        const auto& mode = field( "interface", "themeMode" );
        QCOMPARE( sanitizeProfileValue( mode, 1.6 ).toInt(), 2 );
        QCOMPARE( sanitizeProfileValue( mode, 7 ).toInt(), 2 );
        QCOMPARE( sanitizeProfileValue( mode, -3 ).toInt(), 0 );
    }

    void sanitizeValueAcceptsOnlyColors()
    {
        const auto& accent = field( "interface", "accentColor" );
        QCOMPARE( sanitizeProfileValue( accent, "#FF8800" ).toString(),
                  QString( "#ff8800" ) );
        QVERIFY(
            !sanitizeProfileValue( accent, "javascript:alert(1)" ).isValid() );
        QVERIFY( !sanitizeProfileValue( accent, "" ).isValid() );
    }

    // ------------------------------------------------ whole profiles
    void sanitizeProfileDropsUnknownData()
    {
        QJsonObject in{
            { "id", "user-1" },
            { "name", QString( "  My\tprofile\x01  " ) },
            { "category", "racing" },
            { "settings",
              QJsonObject{
                  { "performance",
                    QJsonObject{ { "superSampling", 12.0 },
                                 { "registryHack", true } } },
                  { "system", QJsonObject{ { "cpuPriority", "realtime" } } },
                  { "display", QJsonObject{ { "refreshRate", 1000.0 } } },
                  { "links",
                    QJsonObject{ { "videoProfile", "Sharp" },
                                 { "evil", "x" } } },
              } },
        };
        const auto out = sanitizeProfile( in );
        QCOMPARE( out.value( "name" ).toString(), QString( "My profile" ) );
        QCOMPARE( out.value( "category" ).toString(), QString( "custom" ) );
        const auto s = out.value( "settings" ).toObject();
        QVERIFY( !s.contains( "system" ) );
        QVERIFY( !s.contains( "display" ) );
        const auto perf = s.value( "performance" ).toObject();
        QCOMPARE( perf.size(), 1 );
        QCOMPARE( perf.value( "superSampling" ).toDouble(),
                  field( "performance", "superSampling" ).max );
        const auto links = s.value( "links" ).toObject();
        QCOMPARE( links.size(), 1 );
        QCOMPARE( links.value( "videoProfile" ).toString(),
                  QString( "Sharp" ) );
    }

    void sanitizeProfileRefreshRate()
    {
        auto withRate = []( const QJsonValue& rate )
        {
            return sanitizeProfile( QJsonObject{
                { "name", "x" },
                { "settings",
                  QJsonObject{
                      { "display",
                        QJsonObject{ { "refreshRate", rate } } } } } } );
        };
        auto rateOf = []( const QJsonObject& p )
        {
            return p.value( "settings" )
                .toObject()
                .value( "display" )
                .toObject()
                .value( "refreshRate" );
        };
        QCOMPARE( rateOf( withRate( "max" ) ).toString(), QString( "max" ) );
        QCOMPARE( rateOf( withRate( 120.0 ) ).toDouble(), 120.0 );
        QVERIFY( rateOf( withRate( 5.0 ) ).isUndefined() );
        QVERIFY( rateOf( withRate( "fastest" ) ).isUndefined() );
    }

    void sanitizeProfileLimitsText()
    {
        const auto out = sanitizeProfile(
            QJsonObject{ { "name", QString( 500, QChar( 'a' ) ) },
                         { "description", QString( 500, QChar( 'b' ) ) } } );
        QCOMPARE( out.value( "name" ).toString().size(),
                  profile_rules::k_maxNameLength );
        QCOMPARE( out.value( "description" ).toString().size(),
                  profile_rules::k_maxDescriptionLength );
    }

    void builtinProfilesAreValid()
    {
        const auto builtins = ProfilesTabController::builtinProfiles();
        QVERIFY( builtins.size() >= 4 );
        QSet<QString> ids;
        QSet<QString> categories;
        for ( const auto& v : builtins )
        {
            const auto p = v.toObject();
            // Already clean: sanitizing keeps every setting, and is stable.
            const auto clean = sanitizeProfile( p );
            QCOMPARE( clean.value( "settings" ), p.value( "settings" ) );
            QCOMPARE( clean.value( "name" ), p.value( "name" ) );
            QCOMPARE( sanitizeProfile( clean ), clean );
            QVERIFY( p.value( "builtin" ).toBool() );
            QVERIFY( !p.value( "settings" ).toObject().isEmpty() );
            ids.insert( p.value( "id" ).toString() );
            categories.insert( p.value( "category" ).toString() );
        }
        QCOMPARE( ids.size(), builtins.size() );
        for ( const auto& c : { "gaming", "simulation", "social", "general" } )
        {
            QVERIFY2( categories.contains( c ), c );
        }
    }

    void profileFieldsAreConsistent()
    {
        QSet<QString> keys;
        for ( const auto& f : profileFields() )
        {
            QVERIFY( QString( "bids" ).contains( QChar( f.type ) ) );
            if ( f.type == 'i' || f.type == 'd' )
            {
                QVERIFY2( f.min < f.max, f.key );
            }
            const auto key = QString( "%1/%2" ).arg( f.section, f.key );
            QVERIFY2( !keys.contains( key ), qPrintable( key ) );
            keys.insert( key );
        }
    }

    // ------------------------------------------------------------ theme
    void accentParsing()
    {
        QCOMPARE( ThemeController::parseAccent( "#22d3ee" ),
                  QColor( "#22d3ee" ) );
        QCOMPARE( ThemeController::parseAccent( " #22D3EE " ),
                  QColor( "#22d3ee" ) );
        QCOMPARE( ThemeController::parseAccent( "not a color" ),
                  QColor( "#3b8eea" ) );
        // Transparent accents would make controls invisible.
        QCOMPARE( ThemeController::parseAccent( "#00ff0000" ).alpha(), 255 );
    }

    void themeClamps()
    {
        QCOMPARE( ThemeController::clampDouble(
                      std::numeric_limits<double>::quiet_NaN(), 0.5, 1.0 ),
                  0.5 );
        QCOMPARE( ThemeController::clampDouble( 9.0, 0.5, 1.0 ), 1.0 );
        QCOMPARE( ThemeController::clampInt( -4, 0, 2 ), 0 );
        QCOMPARE( ThemeController::clampInt( 1, 0, 2 ), 1 );
    }

    void accentPresetsAreValid()
    {
        ThemeController theme;
        const auto presets = theme.accentPresets();
        QVERIFY( !presets.isEmpty() );
        for ( const auto& p : presets )
        {
            QVERIFY2( QColor::isValidColorName( p ), qPrintable( p ) );
        }
    }

    // ---------------------------------------------------------- backups
    void backupCreateListDelete()
    {
        const auto name = settings::createBackup( "manual" );
        QVERIFY( !name.empty() );
        bool listed = false;
        for ( const auto& b : settings::listBackups() )
        {
            listed = listed || b.fileName == name;
        }
        QVERIFY( listed );
        QVERIFY( settings::deleteBackup( name ) );
        QVERIFY( !settings::deleteBackup( name ) );
    }

    void backupDeleteRejectsPaths()
    {
        QVERIFY( !settings::deleteBackup( "../AdvancedSettings.ini" ) );
        QVERIFY( !settings::deleteBackup( "/etc/passwd" ) );
        QVERIFY( !settings::deleteBackup( "" ) );
    }

    void automaticBackupsRotate()
    {
        const QDir dir( QString::fromStdString( settings::backupDirectory() ) );
        QVERIFY( QDir().mkpath( dir.path() ) );
        const auto base = QDateTime::currentDateTime().addDays( -30 );
        for ( int i = 0; i < 5; ++i )
        {
            const auto when = base.addDays( i );
            QFile f( dir.filePath(
                QString( "settings-%1-auto.ini" )
                    .arg( when.toString( "yyyyMMdd-HHmmss" ) ) ) );
            QVERIFY( f.open( QIODevice::WriteOnly ) );
            f.write( "[x]\n" );
            f.close();
            QVERIFY( f.open( QIODevice::ReadWrite ) );
            QVERIFY( f.setFileTime( when, QFileDevice::FileModificationTime ) );
            f.close();
        }
        QFile manual( dir.filePath( "settings-20000101-000000-manual.ini" ) );
        QVERIFY( manual.open( QIODevice::WriteOnly ) );
        manual.close();

        settings::pruneBackups( 2 );

        int autos = 0;
        for ( const auto& b : settings::listBackups() )
        {
            if ( b.fileName.find( "-auto" ) != std::string::npos )
            {
                ++autos;
            }
        }
        QCOMPARE( autos, 2 );
        // The newest automatic copies are the ones kept.
        QVERIFY( QFile::exists( dir.filePath(
            QString( "settings-%1-auto.ini" )
                .arg( base.addDays( 4 ).toString( "yyyyMMdd-HHmmss" ) ) ) ) );
        // Manual backups never rotate.
        QVERIFY( manual.exists() );
    }

    void stagedRestoreCanBeCancelled()
    {
        const auto name = settings::createBackup( "manual" );
        QVERIFY( !name.empty() );
        QVERIFY( !settings::stageRestore( "../../somewhere.ini" ) );
        QVERIFY( settings::stageRestore( name ) );
        QVERIFY( settings::hasPendingOperations() );
        settings::cancelPendingOperations();
        QVERIFY( !settings::hasPendingOperations() );
    }

    void categoryResetOnlyForKnownGroups()
    {
        QVERIFY( !settings::stageCategoryReset( "General" ) );
        QVERIFY( !settings::stageCategoryReset( "../x" ) );
        const auto groups = settings::resettableGroups();
        QVERIFY( !groups.empty() );
        QVERIFY( settings::stageCategoryReset( groups.front() ) );
        settings::cancelPendingOperations();
    }
};

QTEST_GUILESS_MAIN( TestV2Logic )
#include "tst_v2logic.moc"
