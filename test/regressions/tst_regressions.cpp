// One test per bug that was found in an audit or reported by a user, so that
// it can't come back unnoticed. Nothing here needs SteamVR.
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>
#include <cmath>
#include <limits>

#include "../../src/alarm_clock/alarm_schedule.h"
#include "../../src/application_strings.h"
#include "../../src/keyboard_input/key_scan.h"
#include "../../src/settings/settings.h"
#include "../../src/tabcontrollers/ChaperoneProfile.h"
#include "../../src/tabcontrollers/DiagnosticsTabController.h"
#include "../../src/tabcontrollers/ProfilesTabController.h"
#include "../../src/tabcontrollers/audiomanager/AudioManager.h"
#include "../../src/utils/ChaperoneDimmer.h"
#include "../../src/utils/ChaperoneUtils.h"

using namespace advsettings;

namespace
{
// Four walls of a room, half a side long in every direction.
std::vector<vr::HmdQuad_t> room( float half )
{
    const float x[4] = { -half, half, half, -half };
    const float z[4] = { -half, -half, half, half };
    std::vector<vr::HmdQuad_t> quads( 4 );
    for ( std::size_t i = 0; i < 4; ++i )
    {
        const auto n = ( i + 1 ) % 4;
        quads[i].vCorners[0] = { { x[i], 0.0f, z[i] } };
        quads[i].vCorners[1] = { { x[i], 2.4f, z[i] } };
        quads[i].vCorners[2] = { { x[n], 2.4f, z[n] } };
        quads[i].vCorners[3] = { { x[n], 0.0f, z[n] } };
    }
    return quads;
}

vr::HmdMatrix34_t pose( float x, float y, float z )
{
    return { { { 1, 0, 0, x }, { 0, 1, 0, y }, { 0, 0, 1, z } } };
}

ChaperoneProfile geometryProfile( const std::vector<vr::HmdQuad_t>& quads )
{
    ChaperoneProfile p;
    p.profileName = "Room";
    p.includesChaperoneGeometry = true;
    p.chaperoneGeometryQuads = quads;
    p.standingCenter = pose( 0.5f, 1.0f, -0.25f );
    p.playSpaceAreaX = 3.0f;
    p.playSpaceAreaZ = 2.0f;
    p.includesFadeDistance = true;
    p.fadeDistance = 0.9f;
    return p;
}

ChaperoneProfile reload( const ChaperoneProfile& p )
{
    auto data = p.saveSettings();
    ChaperoneProfile out;
    out.loadSettings( data );
    return out;
}

void compareGeometry( const ChaperoneProfile& actual,
                      const ChaperoneProfile& expected )
{
    QVERIFY( actual.includesChaperoneGeometry );
    QCOMPARE( actual.chaperoneGeometryQuads.size(),
              expected.chaperoneGeometryQuads.size() );
    QCOMPARE( actual.chaperoneGeometryQuads.back().vCorners[0].v[0],
              expected.chaperoneGeometryQuads.back().vCorners[0].v[0] );
    QCOMPARE( actual.standingCenter.m[0][0], 1.0f );
    QCOMPARE( actual.standingCenter.m[1][3], 1.0f );
    QCOMPARE( actual.playSpaceAreaX, 3.0f );
    QCOMPARE( actual.playSpaceAreaZ, 2.0f );
    QCOMPARE( actual.fadeDistance, 0.9f );
}
} // namespace

class TestRegressions : public QObject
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

    // ------------------------------------------------------ settings file
    // Must run first: the settings file is read once per process.
    void unreadableSettingsAreKeptWhenThereIsNoBackup()
    {
        const QByteArray damaged = "[audioSettings\nsomething=1\n";
        const QDir dir( m_config.filePath( "AdvancedSettings-Team" ) );
        QVERIFY( QDir().mkpath( dir.path() ) );
        const auto path = dir.filePath(
            QString( application_strings::applicationName ) + ".ini" );
        QFile f( path );
        QVERIFY( f.open( QIODevice::WriteOnly ) );
        f.write( damaged );
        f.close();

        QCOMPARE(
            QString::fromStdString( settings::initializeAndGetSettingsPath() ),
            path );
        QVERIFY( !settings::recoveredFromCorruption() );

        // The damaged file is still there for the user to repair
        const auto copy
            = QString::fromStdString( settings::unreadableSettingsCopy() );
        QVERIFY( !copy.isEmpty() );
        QFile kept( copy );
        QVERIFY( kept.open( QIODevice::ReadOnly ) );
        QCOMPARE( kept.readAll(), damaged );

        // and the rest of the session works, backups included
        settings::setSetting(
            settings::BoolSetting::APPLICATION_previousShutdownSafe, false );
        const auto backup = settings::createBackup( "manual" );
        QVERIFY( !backup.empty() );
        QVERIFY( settings::deleteBackup( backup ) );
    }

    void lostSettingsAreReportedInDiagnostics()
    {
        ConfigCheckInput in;
        in.hmdConnected = true;
        const auto before = runConfigChecks( in ).size();
        in.unreadableSettingsCopy = "/tmp/settings.ini.broken";
        const auto issues = runConfigChecks( in );
        QCOMPARE( issues.size(), before + 1 );
        QVERIFY( issues.first().toMap()["detail"].toString().contains(
            in.unreadableSettingsCopy ) );
    }

    void backupsMadeBeforeAChangeRotate()
    {
        const QDir dir( QString::fromStdString( settings::backupDirectory() ) );
        QVERIFY( QDir().mkpath( dir.path() ) );
        const auto base = QDateTime::currentDateTime().addDays( -30 );
        QStringList names;
        for ( int i = 0; i < 14; ++i )
        {
            const auto when = base.addDays( i );
            names << QString( "settings-%1-before-profile.ini" )
                         .arg( when.toString( "yyyyMMdd-HHmmss" ) );
            QFile f( dir.filePath( names.last() ) );
            QVERIFY( f.open( QIODevice::WriteOnly ) );
            f.write( "[x]\ny=1\n" );
            f.flush();
            QVERIFY( f.setFileTime( when, QFileDevice::FileModificationTime ) );
        }
        // The oldest one is about to be restored, it must survive
        QVERIFY( settings::stageRestore( names.first().toStdString() ) );

        QVERIFY( !settings::createBackup( "before-restore" ).empty() );

        QCOMPARE( dir.entryList( { "*-before-*.ini" } ).size(), 11 );
        QVERIFY( QFile::exists( dir.filePath( names.first() ) ) );
        QVERIFY( !QFile::exists( dir.filePath( names.at( 1 ) ) ) );
        QVERIFY( QFile::exists( dir.filePath( names.last() ) ) );
        settings::cancelPendingOperations();
    }

    // --------------------------------------------------- exported profiles
    void exportedProfilesDontOverwriteEachOther()
    {
        const QTemporaryDir dir;
        const auto save = [&dir]( const QString& name, const QString& id )
        {
            const auto file = profileExportFileName( dir.path(), name, id );
            QFile f( dir.filePath( file ) );
            if ( f.open( QIODevice::WriteOnly ) )
            {
                f.write(
                    QJsonDocument( QJsonObject{ { "id", id } } ).toJson() );
            }
            return file;
        };
        const auto first = save( "Race: night", "user-1" );
        const auto second = save( "Race? night", "user-2" );
        QVERIFY( first != second );
        QVERIFY( second.endsWith( ".ovrasprofile.json" ) );
        // Exporting the same profile again replaces its own file
        QCOMPARE( save( "Race: night", "user-1" ), first );
        QCOMPARE( save( "Race? night", "user-2" ), second );
        // Letters of every alphabet are kept
        QCOMPARE( save( QString::fromUtf8( "Soir\xC3\xA9" ), "user-3" ),
                  QString::fromUtf8( "Soir\xC3\xA9.ovrasprofile.json" ) );
    }

    // ------------------------------------------------- chaperone profiles
    void chaperoneProfileKeepsItsGeometry()
    {
        const auto p = geometryProfile( room( 1.5f ) );
        compareGeometry( reload( p ), p );
    }

    // Up to 2.1.0, saving over an existing profile wrote the walls of both
    // rooms but the count of the new one, and everything after them was read
    // from the wrong place.
    void chaperoneProfileSavedTwiceBefore220IsRepaired()
    {
        const auto expected = geometryProfile( room( 1.5f ) );
        auto damaged = expected;
        const auto old = room( 9.0f );
        damaged.chaperoneGeometryQuads.insert(
            damaged.chaperoneGeometryQuads.end(), old.begin(), old.end() );

        auto good = damaged.saveSettings();
        settings::SettingsObjectData data;
        data.addValue( good.getNextValueOrDefault( "" ) );
        good.getNextValueOrDefault( 0 );
        data.addValue( 4 );
        while ( good.hasValuesOfType<bool>() )
        {
            data.addValue( good.getNextValueOrDefault( false ) );
        }
        while ( good.hasValuesOfType<int>() )
        {
            data.addValue( good.getNextValueOrDefault( 0 ) );
        }
        while ( good.hasValuesOfType<double>() )
        {
            data.addValue( good.getNextValueOrDefault( 0.0 ) );
        }

        ChaperoneProfile loaded;
        loaded.loadSettings( data );
        compareGeometry( loaded, expected );
    }

    void chaperoneGeometryThatWouldBreakTheRoomIsRefused()
    {
        QVERIFY( geometryProfile( room( 1.5f ) ).hasUsableGeometry() );
        QVERIFY( !geometryProfile( {} ).hasUsableGeometry() );
        // All walls in one point
        QVERIFY( !geometryProfile( room( 0.0f ) ).hasUsableGeometry() );

        auto zeroPose = geometryProfile( room( 1.5f ) );
        zeroPose.standingCenter = {};
        QVERIFY( !zeroPose.hasUsableGeometry() );

        auto notFinite = geometryProfile( room( 1.5f ) );
        notFinite.chaperoneGeometryQuads[2].vCorners[1].v[0]
            = std::numeric_limits<float>::quiet_NaN();
        QVERIFY( !notFinite.hasUsableGeometry() );

        auto badArea = geometryProfile( room( 1.5f ) );
        badArea.playSpaceAreaX = std::numeric_limits<float>::infinity();
        QVERIFY( !badArea.hasUsableGeometry() );
    }

    // -------------------------------------------------- chaperone distance
    // A wall without length gives no distance; the others must still count.
    void nearestWallIgnoresWallsWithoutLength()
    {
        const float nan = std::numeric_limits<float>::quiet_NaN();
        const auto quad = []( float distance )
        {
            utils::ChaperoneQuadData q{};
            q.distance = distance;
            return q;
        };
        QCOMPARE( utils::nearestQuad( { quad( nan ), quad( 0.4f ), quad( 2 ) } )
                      .distance,
                  0.4f );
        QCOMPARE( utils::nearestQuad( { quad( 2 ), quad( 0.4f ), quad( nan ) } )
                      .distance,
                  0.4f );
        QCOMPARE( utils::nearestQuad( { quad( 2 ), quad( nan ), quad( 0.4f ) } )
                      .distance,
                  0.4f );
        QVERIFY( std::isnan( utils::nearestQuad( { quad( nan ) } ).distance ) );
        QVERIFY( std::isnan( utils::nearestQuad( {} ).distance ) );
    }

    // ------------------------------------------------------------ audio
    // The index of an unplugged device used to stay on whatever took its place.
    void unpluggedAudioDeviceHasNoIndex()
    {
        const std::vector<AudioDevice> devices{ { "a", "Speakers" },
                                                { "b", "Headset" } };
        QCOMPARE( indexOfDevice( devices, "b" ), 1 );
        QCOMPARE( indexOfDevice( devices, "c" ), -1 );
        QCOMPARE( indexOfDevice( devices, "" ), -1 );
        QCOMPARE( indexOfDevice( {}, "a" ), -1 );
    }

    // ------------------------------------------------------------ alarm
    void alarmIsNotMissedBetweenTwoChecks()
    {
        using alarm_clock::alarmDue;
        const auto at = []( int day, int h, int m, int s, int ms = 0 )
        { return QDateTime( QDate( 2026, 3, day ), QTime( h, m, s, ms ) ); };
        const QTime alarm( 7, 30, 0 );

        QVERIFY(
            !alarmDue( at( 5, 7, 29, 50 ), at( 5, 7, 29, 59, 999 ), alarm ) );
        QVERIFY(
            alarmDue( at( 5, 7, 29, 59, 999 ), at( 5, 7, 30, 0 ), alarm ) );
        // Checks further apart than a second or two, or a loaded computer
        QVERIFY( alarmDue( at( 5, 7, 29, 55 ), at( 5, 7, 30, 5 ), alarm ) );
        // Fires once
        QVERIFY( !alarmDue( at( 5, 7, 30, 0 ), at( 5, 7, 30, 1 ), alarm ) );

        // Around midnight, on both sides
        QVERIFY( alarmDue(
            at( 5, 23, 59, 58 ), at( 6, 0, 0, 1 ), QTime( 0, 0, 0 ) ) );
        QVERIFY( alarmDue(
            at( 5, 23, 59, 58 ), at( 6, 0, 0, 1 ), QTime( 23, 59, 59 ) ) );
        // 01:00 set at 23:59 waits an hour
        QVERIFY( !alarmDue(
            at( 5, 23, 59, 58 ), at( 5, 23, 59, 59 ), QTime( 1, 0, 0 ) ) );

        // First check, and a clock that was set back
        QVERIFY( !alarmDue( QDateTime(), at( 5, 7, 30, 0 ), alarm ) );
        QVERIFY( !alarmDue( at( 5, 7, 31, 0 ), at( 5, 7, 29, 0 ), alarm ) );
    }

    // --------------------------------------------------------- keyboard
    // What VkKeyScanW returns: key in the low byte, modifiers in the high one.
    void typedCharactersUseTheRightModifiers()
    {
        const auto plain = decodeKeyScan( 0x0041, 'a' );
        QCOMPARE( plain.key, 0x41 );
        QVERIFY( !plain.shift && !plain.ctrl && !plain.alt );

        // '1' on a French keyboard is Shift and the '1' key
        const auto shifted = decodeKeyScan( 0x0131, '1' );
        QCOMPARE( shifted.key, 0x31 );
        QVERIFY( shifted.shift && !shifted.ctrl && !shifted.alt );

        // AltGr is Ctrl and Alt
        const auto altGr = decodeKeyScan( 0x0632, '~' );
        QCOMPARE( altGr.key, 0x32 );
        QVERIFY( !altGr.shift && altGr.ctrl && altGr.alt );

        // No such character on the layout: letters and digits keep their key
        QCOMPARE( decodeKeyScan( -1, 'q' ).key, 0x51 );
        QCOMPARE( decodeKeyScan( -1, '7' ).key, 0x37 );
        QVERIFY( !decodeKeyScan( -1, 'q' ).shift );
        QCOMPARE( decodeKeyScan( -1, ';' ).key, 0 );
    }

    // ------------------------------------------------------- dim height
    void dimmingFadesFromTheUsersDistanceAndRestoresIt()
    {
        using namespace std::chrono_literals;
        const utils::ChaperoneDimmer::Clock::time_point start{};
        utils::ChaperoneDimmer dimmer;

        // Standing: nothing to do
        QVERIFY( !dimmer.updateHeadHeight( 1.7f, 0.5f, 1.2f, start ) );
        QVERIFY( !dimmer.isActive() );
        QVERIFY( !dimmer.fade( start ) );

        // Lying down: full distance for five seconds, gone after ten
        QVERIFY( !dimmer.updateHeadHeight( 0.3f, 0.5f, 1.2f, start ) );
        QVERIFY( dimmer.isActive() );
        QCOMPARE( dimmer.userFadeDistance(), 1.2f );
        QCOMPARE( dimmer.fade( start + 1s ).value(), 1.2f );
        QCOMPARE( dimmer.fade( start + 7500ms ).value(), 0.6f );
        QCOMPARE( dimmer.fade( start + 11s ).value(), 0.0f );
        QVERIFY( !dimmer.fade( start + 12s ) );

        // The faded value must not become the user's value
        QVERIFY( !dimmer.updateHeadHeight( 0.3f, 0.5f, 0.0f, start + 12s ) );

        // Standing up again
        QCOMPARE(
            dimmer.updateHeadHeight( 1.7f, 0.5f, 0.0f, start + 13s ).value(),
            1.2f );
        QVERIFY( !dimmer.isActive() );
    }

    void dimmingRestoresTheDistanceWhenItIsSwitchedOff()
    {
        const utils::ChaperoneDimmer::Clock::time_point start{};
        utils::ChaperoneDimmer dimmer;
        dimmer.updateHeadHeight( 0.3f, 0.5f, 1.2f, start );
        // Dim height set to 0 while lying down
        QCOMPARE( dimmer.updateHeadHeight( 0.3f, 0.0f, 0.1f, start ).value(),
                  1.2f );

        // Application closed while lying down
        dimmer.updateHeadHeight( 0.3f, 0.5f, 1.2f, start );
        dimmer.setUserFadeDistance( 0.8f );
        QCOMPARE( dimmer.stop().value(), 0.8f );
        QVERIFY( !dimmer.stop() );
    }
};

QTEST_GUILESS_MAIN( TestRegressions )
#include "tst_regressions.moc"
