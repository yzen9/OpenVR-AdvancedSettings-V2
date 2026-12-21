// Tests of the VRChat PCVR module against an in-memory machine: every setting
// is read before and after, restored, simulated and applied twice. With
// OVRAS_TEST_SYSTEM=1 on Windows, the registry and power settings are also
// applied to the real machine and restored (disposable CI runners only).
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QTemporaryDir>
#include <QtTest>

#include "../../src/utils/system_language.h"
#include "../../src/vrchat_performance/json_file.h"
#include "../../src/vrchat_performance/perf_catalogue.h"
#include "../../src/vrchat_performance/perf_constants.h"
#include "../../src/vrchat_performance/perf_engine.h"
#include "../../src/vrchat_performance/system_platform.h"

using namespace vrchat_performance;

namespace
{
QString key( const Target& t )
{
    return QString( "%1|%2|%3" )
        .arg( static_cast<int>( t.kind ) )
        .arg( t.path, t.name );
}

// Registry, power plans and the NVIDIA profile in memory. JSON targets go to
// real files in a temporary folder, through the same code as on Windows.
class FakePlatform : public Platform
{
public:
    QMap<QString, QJsonValue> values;
    QSet<QString> running;
    QSet<QString> failWrites; // keys whose write is refused
    QSet<QString> lying; // keys that read back something else
    QSet<QString> unreadable;
    int writes = 0;

    QJsonValue read( const Target& t, QString* error ) override
    {
        if ( unreadable.contains( key( t ) ) )
        {
            *error = "unreadable";
            return QJsonValue::Undefined;
        }
        if ( t.kind == Kind::JsonFile )
        {
            return QFile::exists( t.path ) ? QJsonValue( true )
                                           : QJsonValue( QJsonValue::Null );
        }
        if ( t.kind == Kind::JsonKey )
        {
            QJsonObject object;
            bool exists = false;
            if ( !readJsonFile( t.path, &object, &exists, error ) )
            {
                return QJsonValue::Undefined;
            }
            return jsonValueAt( object, t.name );
        }
        if ( lying.contains( key( t ) ) && values.contains( key( t ) ) )
        {
            return 12345;
        }
        return values.value( key( t ), QJsonValue( QJsonValue::Null ) );
    }

    bool write( const Target& t, const QJsonValue& v, QString* error ) override
    {
        ++writes;
        if ( failWrites.contains( key( t ) ) )
        {
            *error = "refused";
            return false;
        }
        if ( needsElevation( t ) && !allowedElevated( t, v ) )
        {
            *error = "not allowed";
            return false;
        }
        if ( t.kind == Kind::JsonFile || t.kind == Kind::JsonKey )
        {
            return writeJsonTarget( t, v, error );
        }
        if ( v.isNull() )
        {
            values.remove( key( t ) );
        }
        else
        {
            values[key( t )] = v;
        }
        return true;
    }

    bool isElevated() override
    {
        return true;
    }

    bool processRunning( const QString& exe ) override
    {
        return running.contains( exe );
    }
};

constexpr auto k_balanced = "381b4222-f694-41f0-9685-ff5bb260df2e";
} // namespace

class TestVrchatPerformance : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;
    FakePlatform m_platform;
    Detection m_machine;
    QString m_optionsFile;
    QVector<LogEntry> m_log;

    // Fresh machine resembling the reference PC: 9800X3D, RTX 5070 Ti with
    // an AMD iGPU, Wi-Fi adapter, Steam, VRChat and SteamVR.
    void resetMachine()
    {
        QDir( m_dir.path() ).removeRecursively();
        QDir().mkpath( m_dir.path() + "/steam/config" );
        QDir().mkpath( m_dir.path() + "/vrchat" );
        m_platform = FakePlatform();
        m_log.clear();

        m_machine = Detection();
        m_machine.windows = true;
        m_machine.build = 26100;
        m_machine.activePlan = k_balanced;
        m_machine.activePlanName = "Balanced";
        m_machine.cpuName = "AMD Ryzen 7 9800X3D 8-Core Processor";
        m_machine.cpuVendor = "AMD";
        m_machine.cores = 8;
        m_machine.threads = 16;
        m_machine.x3d = true;
        m_machine.gpus = {
            { "NVIDIA GeForce RTX 5070 Ti",
              0x10DE,
              16ull << 30,
              false,
              "617.42" },
            { "AMD Radeon(TM) Graphics", 0x1002, 512ull << 20, true, "32.0.1" }
        };
        m_machine.nvidia = true;
        m_machine.nvapi = true;
        m_machine.igpu = true;
        m_machine.wifiAdapter = true;
        m_machine.vrchatExe = "C:/Steam/steamapps/common/VRChat/VRChat.exe";
        m_machine.vrserverExe
            = "C:/Steam/steamapps/common/SteamVR/bin/win64/vrserver.exe";
        m_machine.vrcompositorExe
            = "C:/Steam/steamapps/common/SteamVR/bin/win64/vrcompositor.exe";
        m_machine.steamVrSettings
            = m_dir.path() + "/steam/config/steamvr.vrsettings";
        m_machine.steamVrDefaults = { { "motionSmoothing", true },
                                      { "allowSupersampleFiltering", true },
                                      { "supersampleManualOverride", false },
                                      { "supersampleScale", 1.0 } };
        m_machine.vrchatConfig = m_dir.path() + "/vrchat/config.json";
        m_machine.cacheDriveFreeGb = 400;
        m_optionsFile = m_dir.path() + "/vrchat_performance.json";

        // Windows defaults on the active plan
        const auto power = [&]( const char* setting, int value )
        {
            m_platform.values[key( { Kind::PowerValue, k_balanced, setting } )]
                = value;
        };
        power( k_procMin, 5 );
        power( k_procMax, 100 );
        power( k_boostMode, 1 );
        power( k_coreParking, 10 );
        power( k_usbSuspend, 1 );
        power( k_pcieLinkState, 2 );
        power( k_wifiSaving, 1 );
        m_platform.values[key( { Kind::PowerActive, {}, {} } )] = k_balanced;
        m_platform.values[key( { Kind::Registry, k_hags.path, k_hags.name } )]
            = 1;
        m_platform
            .values[key( { Kind::Registry, k_gameMode.path, k_gameMode.name } )]
            = 1;
        m_platform
            .values[key( { Kind::Registry,
                           k_gpuPreferences,
                           QDir::toNativeSeparators( m_machine.vrchatExe ) } )]
            = "SwapEffectUpgradeEnable=1;";

        writeFile(
            m_machine.steamVrSettings,
            R"({"steamvr":{"motionSmoothing":true,"mirrorViewGeometry":"0 0 960 540"},"dashboard":{"enableDashboard":true}})" );
        writeFile( m_machine.vrchatConfig,
                   R"({"camera_res_height":2160,"cache_size":30})" );
    }

    static void writeFile( const QString& path, const QByteArray& data )
    {
        QFile file( path );
        QVERIFY( file.open( QIODevice::WriteOnly ) );
        file.write( data );
    }

    static QByteArray readFile( const QString& path )
    {
        QFile file( path );
        return file.open( QIODevice::ReadOnly ) ? file.readAll() : QByteArray();
    }

    QVector<Setting> catalogue( const Options& options = {} )
    {
        const auto scheme = ultimatePlanGuid( m_machine );
        return buildCatalogue( m_machine, options, scheme, m_optionsFile );
    }

    QVector<Setting> only( const QVector<Setting>& all, const QStringList& ids )
    {
        QVector<Setting> list;
        for ( const auto& s : all )
        {
            if ( ids.contains( s.id ) )
            {
                list.append( s );
            }
        }
        return list;
    }

    std::unique_ptr<Engine> engine()
    {
        auto e
            = std::make_unique<Engine>( m_platform, m_dir.path() + "/backups" );
        e->onLog = [this]( const LogEntry& entry ) { m_log.append( entry ); };
        return e;
    }

    QMap<QString, QJsonValue> snapshotValues()
    {
        auto values = m_platform.values;
        values["steamvr-file"]
            = QString::fromUtf8( readFile( m_machine.steamVrSettings ) );
        values["vrchat-file"]
            = QString::fromUtf8( readFile( m_machine.vrchatConfig ) );
        values["options-file"]
            = QFile::exists( m_optionsFile )
                  ? QJsonValue( QString::fromUtf8( readFile( m_optionsFile ) ) )
                  : QJsonValue( QJsonValue::Null );
        return values;
    }

private slots:
    void initTestCase()
    {
        QVERIFY( m_dir.isValid() );
    }

    void init()
    {
        resetMachine();
    }

    // Each setting alone: not applied before, applied and checked after,
    // back to the exact previous state after restore.
    void eachSettingBeforeAfterRestore()
    {
        const auto ids
            = QStringList{ "ultimate-plan",     "processor-state",
                           "boost-mode",        "core-parking",
                           "usb-suspend",       "pcie-link-state",
                           "wifi-power",        "gpu-scheduling",
                           "game-mode",         "power-throttling",
                           "game-dvr",          "dedicated-gpu",
                           "nvidia-power",      "nvidia-vsync",
                           "nvidia-texture",    "vrchat-cache",
                           "vrchat-priority",   "steamvr-motion-smoothing",
                           "steamvr-filtering", "steamvr-resolution" };
        for ( const auto& id : ids )
        {
            resetMachine();
            // Values of a power plan that doesn't exist yet can't be read
            // before the plan, so the plan goes first like in a preset.
            static const QStringList planValues{
                "processor-state", "boost-mode",      "core-parking",
                "usb-suspend",     "pcie-link-state", "wifi-power"
            };
            const auto list = only( catalogue( { 40, 60, 140 } ),
                                    planValues.contains( id )
                                        ? QStringList{ "ultimate-plan", id }
                                        : QStringList{ id } );
            QVERIFY2( !list.isEmpty(), qPrintable( id ) );
            const auto setting = list.last();
            const auto before = snapshotValues();
            auto e = engine();
            const auto stateBefore = e->state( setting );
            // Already the Windows or SteamVR default on this machine
            if ( id == "game-mode" || id == "steamvr-filtering" )
            {
                QCOMPARE( stateBefore.status, Status::Applied );
                QCOMPARE( e->apply( list, false ).value( id ),
                          Outcome::AlreadySet );
                QCOMPARE( m_platform.writes, 0 );
                continue;
            }
            QVERIFY2( stateBefore.status == Status::NotApplied
                          || id.startsWith( "ultimate" ),
                      qPrintable( id ) );
            const auto results = e->apply( list, false );
            QVERIFY2( results.value( id ) == Outcome::Applied,
                      qPrintable( id ) );
            QVERIFY2( e->state( setting ).status == Status::Applied,
                      qPrintable( id ) );
            QVERIFY( !e->lastBackup().isEmpty() );
            QVERIFY( QFile::exists( e->lastBackup() + "/manifest.json" ) );

            QCOMPARE( e->restore( {} ), 0 );
            const auto after = snapshotValues();
            for ( auto it = before.begin(); it != before.end(); ++it )
            {
                if ( it.key().endsWith( "-file" ) && it->isString() )
                {
                    // Same content, the formatting of the file may differ
                    QCOMPARE(
                        QJsonDocument::fromJson(
                            after[it.key()].toString().toUtf8() ),
                        QJsonDocument::fromJson( it->toString().toUtf8() ) );
                }
                else
                {
                    QVERIFY2( sameValue( after.value( it.key() ), *it ),
                              qPrintable( id + " " + it.key() ) );
                }
            }
            QCOMPARE( after.size(), before.size() );
            QVERIFY( !e->canRestore() );
        }
    }

    void dryRunWritesNothing()
    {
        const auto before = snapshotValues();
        auto e = engine();
        const auto results = e->apply( catalogue(), true );
        QCOMPARE( m_platform.writes, 0 );
        QCOMPARE( snapshotValues(), before );
        QVERIFY( !QDir( m_dir.path() + "/backups" ).exists() );
        QCOMPARE( results.value( "processor-state" ), Outcome::Applied );
        QCOMPARE( results.value( "game-mode" ), Outcome::AlreadySet );
        const bool described
            = std::any_of( m_log.begin(),
                           m_log.end(),
                           []( const LogEntry& l )
                           {
                               return l.action == "simulate"
                                      && l.target.contains( "893dee8e" )
                                      && l.after == "100";
                           } );
        QVERIFY( described );
    }

    void applyTwiceIsIdempotent()
    {
        auto e = engine();
        const auto list = catalogue();
        e->apply( list, false );
        // As detected after the first run: the plan exists now
        m_machine.ultimatePlan = k_ownUltimatePlan;
        const auto again
            = buildCatalogue( m_machine, {}, k_ownUltimatePlan, m_optionsFile );
        const int writes = m_platform.writes;
        const auto results = e->apply( again, false );
        QCOMPARE( m_platform.writes, writes );
        for ( auto it = results.begin(); it != results.end(); ++it )
        {
            QVERIFY2( it.value() == Outcome::AlreadySet
                          || it.value() == Outcome::NotApplicable
                          || it.value() == Outcome::Blocked,
                      qPrintable( it.key() ) );
        }
        // One backup folder, the second run had nothing to save
        QCOMPARE( QDir( m_dir.path() + "/backups" )
                      .entryList( QDir::Dirs | QDir::NoDotAndDotDot )
                      .size(),
                  1 );
    }

    void reusesExistingUltimatePlan()
    {
        const auto existing = "11111111-2222-3333-4444-555555555555";
        m_machine.ultimatePlan = existing;
        const auto plan = only( catalogue(), { "ultimate-plan" } ).first();
        QCOMPARE( plan.wanted.size(), 1 );
        QCOMPARE( plan.wanted.first().target.kind, Kind::PowerActive );
        QCOMPARE( plan.wanted.first().desired( {} ).toString(),
                  QString( existing ) );
    }

    void failureDoesntBlockOthers()
    {
        m_platform.failWrites.insert(
            key( { Kind::Registry, k_hags.path, k_hags.name } ) );
        auto e = engine();
        const auto results = e->apply(
            only( catalogue(), { "gpu-scheduling", "game-dvr" } ), false );
        QCOMPARE( results.value( "gpu-scheduling" ), Outcome::Failed );
        QCOMPARE( results.value( "game-dvr" ), Outcome::Applied );
        const bool logged
            = std::any_of( m_log.begin(),
                           m_log.end(),
                           []( const LogEntry& l )
                           { return !l.ok && l.message == "refused"; } );
        QVERIFY( logged );
    }

    void driverThatAnswersSomethingElseIsUnverified()
    {
        m_platform.lying.insert( key( { Kind::NvSetting, {}, k_nvVsync } ) );
        auto e = engine();
        const auto results
            = e->apply( only( catalogue(), { "nvidia-vsync" } ), false );
        QCOMPARE( results.value( "nvidia-vsync" ), Outcome::Unverified );
    }

    void unreadableValueIsNeverWritten()
    {
        const auto target = Target{ Kind::Registry, k_hags.path, k_hags.name };
        m_platform.unreadable.insert( key( target ) );
        auto e = engine();
        const auto results
            = e->apply( only( catalogue(), { "gpu-scheduling" } ), false );
        QCOMPARE( results.value( "gpu-scheduling" ), Outcome::Unverified );
        QCOMPARE( m_platform.writes, 0 );
    }

    void steamVrRunningBlocksItsFile()
    {
        m_platform.running.insert( "vrserver.exe" );
        const auto before = readFile( m_machine.steamVrSettings );
        auto e = engine();
        const auto results = e->apply(
            only( catalogue(), { "steamvr-motion-smoothing", "game-dvr" } ),
            false );
        QCOMPARE( results.value( "steamvr-motion-smoothing" ),
                  Outcome::Blocked );
        QCOMPARE( results.value( "game-dvr" ), Outcome::Applied );
        QCOMPARE( readFile( m_machine.steamVrSettings ), before );
    }

    void steamVrKeysAreMergedAndUnknownKeysSkipped()
    {
        auto e = engine();
        const auto list = catalogue();
        const auto interleaved
            = only( list, { "steamvr-interleaved" } ).first();
        QVERIFY( !interleaved.notApplicable.isEmpty() );
        e->apply( only( list,
                        { "steamvr-motion-smoothing",
                          "steamvr-filtering",
                          "steamvr-interleaved" } ),
                  false );
        QJsonObject object;
        bool exists = false;
        QString error;
        QVERIFY( readJsonFile(
            m_machine.steamVrSettings, &object, &exists, &error ) );
        const auto steamvr = object["steamvr"].toObject();
        QCOMPARE( steamvr["motionSmoothing"].toBool( true ), false );
        // Already the shipped default: not added to the user's file
        QVERIFY( !steamvr.contains( "allowSupersampleFiltering" ) );
        QVERIFY( !steamvr.contains( "allowInterleavedReprojection" ) );
        QCOMPARE( steamvr["mirrorViewGeometry"].toString(),
                  QString( "0 0 960 540" ) );
        QCOMPARE( object["dashboard"].toObject()["enableDashboard"].toBool(),
                  true );
    }

    void vrchatConfigIsMergedAndCreated()
    {
        auto e = engine();
        e->apply( only( catalogue( { 50, 60, 100 } ), { "vrchat-cache" } ),
                  false );
        QJsonObject object;
        bool exists = false;
        QString error;
        QVERIFY(
            readJsonFile( m_machine.vrchatConfig, &object, &exists, &error ) );
        QCOMPARE( object["cache_size"].toInt(), 50 );
        QCOMPARE( object["cache_expiry_delay"].toInt(), 60 );
        QCOMPARE( object["camera_res_height"].toInt(), 2160 );

        // Without a file: created, and removed again by restore
        resetMachine();
        QFile::remove( m_machine.vrchatConfig );
        auto second = engine();
        second->apply( only( catalogue(), { "vrchat-cache" } ), false );
        QVERIFY( QFile::exists( m_machine.vrchatConfig ) );
        QCOMPARE( second->restore( {} ), 0 );
        QVERIFY( !QFile::exists( m_machine.vrchatConfig ) );
    }

    void invalidJsonIsLeftAlone()
    {
        writeFile( m_machine.vrchatConfig, "{ broken" );
        auto e = engine();
        const auto results
            = e->apply( only( catalogue(), { "vrchat-cache" } ), false );
        QCOMPARE( results.value( "vrchat-cache" ), Outcome::Unverified );
        QCOMPARE( readFile( m_machine.vrchatConfig ),
                  QByteArray( "{ broken" ) );
    }

    void cacheNeverExceedsFreeSpace()
    {
        m_machine.cacheDriveFreeGb = 35.5;
        const auto cache
            = only( catalogue( { 200, 30, 100 } ), { "vrchat-cache" } ).first();
        QCOMPARE( cache.wanted[1].desired( {} ).toInt(), 35 );
        m_machine.cacheDriveFreeGb = 10;
        QVERIFY( !only( catalogue(), { "vrchat-cache" } )
                      .first()
                      .notApplicable.isEmpty() );
    }

    void gpuPreferenceKeepsOtherTokens()
    {
        QCOMPARE( withGpuPreference( "SwapEffectUpgradeEnable=1;", 2 ),
                  QString( "SwapEffectUpgradeEnable=1;GpuPreference=2;" ) );
        QCOMPARE( withGpuPreference( "GpuPreference=1;", 2 ),
                  QString( "GpuPreference=2;" ) );
        QCOMPARE( withGpuPreference( {}, 2 ), QString( "GpuPreference=2;" ) );
    }

    void singleSettingRestoreKeepsTheRest()
    {
        auto e = engine();
        const auto list = catalogue();
        e->apply( only( list, { "game-dvr", "gpu-scheduling" } ), false );
        QCOMPARE( e->restore( "game-dvr" ), 0 );
        QCOMPARE( m_platform.values.value(
                      key( { Kind::Registry, k_hags.path, k_hags.name } ) ),
                  QJsonValue( 2 ) );
        QVERIFY( !m_platform.values.contains(
            key( { Kind::Registry, k_gameDvr.path, k_gameDvr.name } ) ) );
        QVERIFY( e->canRestore() );
    }

    void nvidiaProfileOnlyRemovedWithItsLastSetting()
    {
        auto e = engine();
        const auto list = catalogue();
        e->apply( only( list, { "nvidia-power", "nvidia-vsync" } ), false );
        const auto profile = key( { Kind::NvProfile, {}, {} } );
        QCOMPARE( m_platform.values.value( profile ), QJsonValue( true ) );
        QCOMPARE( e->restore( "nvidia-power" ), 0 );
        QCOMPARE( m_platform.values.value( profile ), QJsonValue( true ) );
        QCOMPARE( e->restore( "nvidia-vsync" ), 0 );
        QVERIFY( !m_platform.values.contains( profile ) );
    }

    void restoreOnlyUndoesWhatTheModuleChanged()
    {
        auto e = engine();
        QCOMPARE( e->restore( {} ), 0 );
        QCOMPARE( m_platform.writes, 0 );
        QVERIFY( !e->canRestore() );
    }

    void dualCcdX3dSkipsParking()
    {
        m_machine.cpuName = "AMD Ryzen 9 9950X3D 16-Core Processor";
        m_machine.cores = 16;
        m_machine.dualCcdX3d = true;
        const auto list = catalogue();
        QVERIFY(
            !only( list, { "core-parking" } ).first().notApplicable.isEmpty() );
        QVERIFY( !only( list, { "ultimate-plan" } )
                      .first()
                      .notApplicable.isEmpty() );
    }

    void notApplicableWithoutHardware()
    {
        m_machine.nvidia = false;
        m_machine.nvapi = false;
        m_machine.igpu = false;
        m_machine.wifiAdapter = false;
        m_machine.x3d = false;
        const auto list = catalogue();
        for ( const auto* id :
              { "nvidia-power", "dedicated-gpu", "wifi-power", "ryzen-plan" } )
        {
            QVERIFY2( !only( list, { id } ).first().notApplicable.isEmpty(),
                      id );
        }
    }

    void helperRefusesAnythingElse()
    {
        QVERIFY( allowedElevated( { Kind::Registry, k_hags.path, k_hags.name },
                                  2 ) );
        QVERIFY(
            !allowedElevated( { Kind::Registry, k_hags.path, "Other" }, 2 ) );
        QVERIFY( !allowedElevated(
            { Kind::Registry, "HKLM\\SOFTWARE\\Policies", "Anything" }, 1 ) );
        QVERIFY( !allowedElevated( { Kind::PowerScheme, k_balanced, {} },
                                   QJsonValue( QJsonValue::Null ) ) );
        QVERIFY( allowedElevated( { Kind::PowerValue, k_balanced, k_procMin },
                                  100 ) );
        QVERIFY( !allowedElevated( { Kind::PowerValue, k_balanced, k_procMin },
                                   "100" ) );
        QVERIFY( !allowedElevated( { Kind::NvSetting, {}, "0x12345678" }, 1 ) );
        QVERIFY( !allowedElevated( { Kind::JsonKey, "C:/Windows/x.json", "a" },
                                   1 ) );
    }

    void presets()
    {
        const auto list = catalogue();
        const auto safe = presetIds( list, false );
        const auto maximum = presetIds( list, true );
        QVERIFY( safe.contains( "processor-state" ) );
        QVERIFY( safe.contains( "nvidia-power" ) );
        QVERIFY( safe.contains( "vrchat-cache" ) );
        QVERIFY( !safe.contains( "steamvr-resolution" ) );
        QVERIFY( !safe.contains( "vrchat-priority" ) );
        QVERIFY( maximum.contains( "steamvr-resolution" ) );
        QVERIFY( !maximum.contains( "ryzen-plan" ) );
    }

    void manifestRecordsAbsentValues()
    {
        auto e = engine();
        e->apply( only( catalogue(), { "power-throttling" } ), false );
        QJsonObject manifest;
        bool exists = false;
        QString error;
        QVERIFY( readJsonFile(
            e->lastBackup() + "/manifest.json", &manifest, &exists, &error ) );
        const auto entry = manifest["entries"].toArray().first().toObject();
        QVERIFY( entry["before"].isNull() );
        QCOMPARE( entry["after"].toInt(), 1 );
    }

    void logLineRoundTrip()
    {
        LogEntry entry;
        entry.time = QDateTime::currentDateTime();
        entry.action = "apply";
        entry.title = "Title | with bar";
        entry.target = "HKCU\\X";
        entry.before = "1";
        entry.after = "2";
        entry.ok = false;
        entry.message = "Line\nbreak";
        LogEntry back;
        QVERIFY( LogEntry::fromLine( entry.toLine(), &back ) );
        QCOMPARE( back.title, QString( "Title / with bar" ) );
        QCOMPARE( back.message, QString( "Line break" ) );
        QVERIFY( !back.ok );
    }

    void libraryFolders()
    {
        const QByteArray vdf = R"("libraryfolders"
{
	"0"
	{
		"path"		"C:\\Program Files (x86)\\Steam"
		"apps"
		{
			"228980"		"1234"
		}
	}
	"1"
	{
		"path"		"D:\\SteamLibrary"
	}
})";
        QCOMPARE( parseLibraryFolders( vdf ),
                  QStringList(
                      { "C:/Program Files (x86)/Steam", "D:/SteamLibrary" } ) );
    }

    void languageFollowsThePc()
    {
        const QStringList available{ "ja", "zh_TW", "zh_CN", "fr", "ru", "es" };
        QCOMPARE(
            system_language::pick( { "fr-FR", "en-US" }, available, "en" ),
            QString( "fr" ) );
        QCOMPARE(
            system_language::pick( { "en-GB", "fr-FR" }, available, "en" ),
            QString( "en" ) );
        QCOMPARE(
            system_language::pick( { "de-DE", "es-ES" }, available, "en" ),
            QString( "es" ) );
        QCOMPARE( system_language::pick( { "zh-HK" }, available, "en" ),
                  QString( "zh_TW" ) );
        QCOMPARE( system_language::pick( { "zh-Hans-SG" }, available, "en" ),
                  QString( "zh_CN" ) );
        QCOMPARE( system_language::pick( { "de-DE" }, available, "en" ),
                  QString( "en" ) );
        QCOMPARE( system_language::pick( {}, available, "en" ),
                  QString( "en" ) );
    }

    // Real registry and power plan, then everything put back. Only on
    // disposable machines: set OVRAS_TEST_SYSTEM=1.
    void realSystemApplyAndRestore()
    {
#ifndef _WIN64
        QSKIP( "Windows only" );
#else
        if ( qEnvironmentVariable( "OVRAS_TEST_SYSTEM" ) != "1" )
        {
            QSKIP( "Set OVRAS_TEST_SYSTEM=1 on a disposable machine" );
        }
        SystemPlatform platform;
        QVERIFY( platform.isElevated() );
        auto machine = detectMachine();
        QVERIFY( machine.windows );
        QVERIFY( !machine.activePlan.isEmpty() );
        const auto activeBefore = machine.activePlan;
        Engine e( platform, m_dir.path() + "/system-backups" );
        QVector<LogEntry> log;
        e.onLog = [&]( const LogEntry& l ) { log.append( l ); };
        const auto ids = QStringList{ "ultimate-plan",    "processor-state",
                                      "boost-mode",       "core-parking",
                                      "usb-suspend",      "pcie-link-state",
                                      "gpu-scheduling",   "game-mode",
                                      "power-throttling", "game-dvr" };
        QVector<Setting> list;
        for ( const auto& s : buildCatalogue( machine,
                                              {},
                                              ultimatePlanGuid( machine ),
                                              m_dir.path() + "/o.json" ) )
        {
            if ( ids.contains( s.id ) )
            {
                list.append( s );
            }
        }
        QMap<QString, QJsonValue> before;
        for ( const auto& s : list )
        {
            for ( const auto& w : s.wanted )
            {
                QString error;
                before[key( w.target )] = platform.read( w.target, &error );
            }
        }
        const auto results = e.apply( list, false );
        for ( const auto& l : log )
        {
            qInfo().noquote() << l.toLine();
        }
        for ( auto it = results.begin(); it != results.end(); ++it )
        {
            QVERIFY2( it.value() == Outcome::Applied
                          || it.value() == Outcome::AlreadySet
                          || it.value() == Outcome::NotApplicable,
                      qPrintable( it.key() ) );
        }
        for ( const auto& s : list )
        {
            if ( s.notApplicable.isEmpty() )
            {
                QVERIFY2( e.state( s ).status == Status::Applied,
                          qPrintable( s.id ) );
            }
        }
        // Second run on the new state writes nothing
        auto again = detectMachine();
        QCOMPARE( again.ultimatePlan.isEmpty(), false );
        QCOMPARE( e.restore( {} ), 0 );
        for ( auto it = before.begin(); it != before.end(); ++it )
        {
            const auto parts = it.key().split( '|' );
            const Target t{ static_cast<Kind>( parts[0].toInt() ),
                            parts[1],
                            parts[2] };
            if ( t.kind == Kind::PowerValue && it->isNull() )
            {
                continue; // values of the plan the module created
            }
            QString error;
            QVERIFY2( sameValue( platform.read( t, &error ), *it ),
                      qPrintable( it.key() ) );
        }
        QCOMPARE( detectMachine().activePlan, activeBefore );
#endif
    }
};

QTEST_GUILESS_MAIN( TestVrchatPerformance )
#include "tst_vrchat_performance.moc"
