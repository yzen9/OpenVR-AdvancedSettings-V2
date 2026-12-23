// Pure V2 logic shared by the tab controllers and the unit tests: frame
// statistics, performance classification, configuration checks and global
// profile validation. Nothing here talks to OpenVR or to OverlayController,
// so tests can link it without a running SteamVR.
#include "PerformanceTabController.h"
#include "DiagnosticsTabController.h"
#include "ProfilesTabController.h"
#include <QColor>
#include <QCoreApplication>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <algorithm>
#include <array>
#include <cmath>

namespace advsettings
{
namespace
{
    constexpr std::array<PerformancePreset, 3> k_presets{ {
        { "performance", true, 0.8f, true, false },
        { "balanced", true, 1.0f, true, true },
        { "quality", true, 1.5f, true, true },
    } };

    QVariantMap issue( int severity,
                       const QString& title,
                       const QString& detail,
                       const QString& action = {} )
    {
        return QVariantMap{ { "severity", severity },
                            { "title", title },
                            { "detail", detail },
                            { "action", action } };
    }

} // namespace

// ------------------------------------------------------------ performance

FrameStatsWindow computeFrameStats( const vr::Compositor_CumulativeStats& prev,
                                    const vr::Compositor_CumulativeStats& cur,
                                    double elapsedSeconds )
{
    FrameStatsWindow w;
    // A new scene application restarts the counters; one window is lost.
    if ( elapsedSeconds <= 0.0 || prev.m_nPid != cur.m_nPid
         || cur.m_nNumFramePresents < prev.m_nNumFramePresents
         || cur.m_nNumFrameSubmits < prev.m_nNumFrameSubmits )
    {
        return w;
    }

    const auto presents = cur.m_nNumFramePresents - prev.m_nNumFramePresents;
    const auto submits = cur.m_nNumFrameSubmits - prev.m_nNumFrameSubmits;
    const auto reprojected = cur.m_nNumReprojectedFrames
                             - std::min( cur.m_nNumReprojectedFrames,
                                         prev.m_nNumReprojectedFrames );
    const auto dropped
        = cur.m_nNumDroppedFrames
          - std::min( cur.m_nNumDroppedFrames, prev.m_nNumDroppedFrames );

    w.valid = presents > 0 || submits > 0;
    w.compositorFps = presents / elapsedSeconds;
    w.appFps = submits / elapsedSeconds;
    w.reprojectedFrames = reprojected;
    w.droppedFrames = dropped;
    w.reprojectionRatio
        = presents > 0
              ? std::min( 1.0, static_cast<double>( reprojected ) / presents )
              : 0.0;
    if ( submits > 0 )
    {
        const auto n = static_cast<double>( submits );
        w.appCpuMs = std::max( 0.0,
                               ( cur.m_flSumApplicationCPUTimeMS
                                 - prev.m_flSumApplicationCPUTimeMS )
                                   / n );
        w.appGpuMs = std::max( 0.0,
                               ( cur.m_flSumApplicationGPUTimeMS
                                 - prev.m_flSumApplicationGPUTimeMS )
                                   / n );
        w.compositorCpuMs = std::max(
            0.0,
            ( cur.m_flSumCompositorCPUTimeMS - prev.m_flSumCompositorCPUTimeMS )
                / n );
        w.compositorGpuMs = std::max(
            0.0,
            ( cur.m_flSumCompositorGPUTimeMS - prev.m_flSumCompositorGPUTimeMS )
                / n );
    }
    return w;
}

int PerformanceTabController::classifyPerformance( double gpuMs,
                                                   double cpuMs,
                                                   double budgetMs,
                                                   double reprojection,
                                                   bool hasApp )
{
    if ( !hasApp || budgetMs <= 0.0 )
    {
        return 0;
    }
    const double worst = std::max( gpuMs, cpuMs );
    if ( worst > budgetMs || reprojection > 0.15 )
    {
        return 3;
    }
    if ( worst > budgetMs * 0.85 || reprojection > 0.03 )
    {
        return 2;
    }
    return 1;
}

const PerformancePreset*
    PerformanceTabController::findPreset( const QString& id )
{
    for ( const auto& p : k_presets )
    {
        if ( id == QLatin1String( p.id ) )
        {
            return &p;
        }
    }
    return nullptr;
}

// ------------------------------------------------------------ diagnostics

QVariantList runConfigChecks( const ConfigCheckInput& in )
{
    QVariantList out;
    if ( in.recoveredSettings )
    {
        out << issue( 1,
                      QObject::tr( "Settings were recovered from a backup" ),
                      QObject::tr( "The settings file was unreadable at "
                                   "start-up and the newest backup was "
                                   "used instead." ) );
    }
    if ( !in.unreadableSettingsCopy.isEmpty() )
    {
        out << issue( 2,
                      QObject::tr( "Settings were reset" ),
                      QObject::tr( "The settings file was unreadable at "
                                   "start-up and there was no backup. The old "
                                   "file was kept as %1." )
                          .arg( in.unreadableSettingsCopy ) );
    }
    if ( !in.hmdConnected )
    {
        out << issue( 2,
                      QObject::tr( "Headset not detected" ),
                      QObject::tr( "SteamVR doesn't report a connected HMD. "
                                   "Check the cable, power and link box." ) );
    }
    if ( !in.settingsWritable )
    {
        out << issue( 2,
                      QObject::tr( "Settings can't be saved" ),
                      QObject::tr( "The settings file is read-only. Changes "
                                   "will be lost when the app exits." ) );
    }
    if ( !in.previousShutdownSafe )
    {
        out << issue( 1,
                      QObject::tr( "Last session didn't close cleanly" ),
                      QObject::tr( "The previous run ended unexpectedly. If "
                                   "it keeps happening, start once in Safe "
                                   "Mode and export a diagnostic report." ),
                      QStringLiteral( "safeMode" ) );
    }
    if ( in.superSampleOverride
         && ( !std::isfinite( in.superSampling ) || in.superSampling > 2.5 ) )
    {
        out << issue( 1,
                      QObject::tr( "Very high supersampling" ),
                      QObject::tr( "Render resolution is set to %1%. This "
                                   "costs a lot of GPU time on most systems." )
                          .arg( std::round( in.superSampling * 100.0 ) ),
                      QStringLiteral( "performance" ) );
    }
    if ( in.superSampleOverride && in.superSampling < 0.5 )
    {
        out << issue( 1,
                      QObject::tr( "Very low supersampling" ),
                      QObject::tr( "Render resolution is set to %1%. The "
                                   "image will be visibly blurry." )
                          .arg( std::round( in.superSampling * 100.0 ) ),
                      QStringLiteral( "performance" ) );
    }
    if ( in.vsyncDisabled && in.customTickRateMs > 50 )
    {
        out << issue( 0,
                      QObject::tr( "Slow update rate" ),
                      QObject::tr( "VSync is off and the custom tick rate is "
                                   "%1 ms. Motion features will feel "
                                   "sluggish." )
                          .arg( in.customTickRateMs ),
                      QStringLiteral( "settings" ) );
    }
    if ( in.lowestBattery >= 0.0 && in.lowestBattery < k_lowBatteryLevel )
    {
        out << issue( 1,
                      QObject::tr( "Low battery" ),
                      QObject::tr( "%1 is at %2%." )
                          .arg( in.lowestBatteryDevice )
                          .arg( std::round( in.lowestBattery * 100.0 ) ) );
    }
    if ( in.overlayAlpha < 0.65 )
    {
        out << issue( 0,
                      QObject::tr( "Overlay is very transparent" ),
                      QObject::tr( "Panel opacity is %1%, text may be hard to "
                                   "read in bright scenes." )
                          .arg( std::round( in.overlayAlpha * 100.0 ) ),
                      QStringLiteral( "visuals" ) );
    }
    if ( in.refreshRateKnown && in.preferredRefreshRate > 1.0
         && in.refreshRate > 1.0
         && std::abs( in.preferredRefreshRate - in.refreshRate ) > 1.0 )
    {
        out << issue( 0,
                      QObject::tr( "Refresh rate change pending" ),
                      QObject::tr( "%1 Hz is requested but the headset runs at "
                                   "%2 Hz. Some headsets need a SteamVR "
                                   "restart." )
                          .arg( in.preferredRefreshRate )
                          .arg( in.refreshRate ),
                      QStringLiteral( "performance" ) );
    }
    return out;
}

// --------------------------------------------------------------- profiles

const QStringList& profile_rules::categories()
{
    static const QStringList list{
        "gaming", "simulation", "social", "general", "custom"
    };
    return list;
}

QString cleanProfileText( const QString& s, int maxLen )
{
    QString out = s.simplified();
    out.remove( QRegularExpression( "[\\x00-\\x1f]" ) );
    return out.left( maxLen );
}

const std::vector<ProfileField>& profileFields()
{
    static const std::vector<ProfileField> fields{
        // Rendering, SteamVR settings
        { "performance",
          "supersampleOverride",
          "video",
          "allowSupersampleOverride",
          'b',
          0,
          1 },
        { "performance",
          "superSampling",
          "video",
          "superSampling",
          'd',
          0.2,
          5.0 },
        { "performance",
          "motionSmoothing",
          "video",
          "motionSmoothing",
          'b',
          0,
          1 },
        { "performance",
          "supersampleFiltering",
          "video",
          "allowSupersampleFiltering",
          'b',
          0,
          1 },
        // Appearance
        { "interface", "themeMode", "theme", "themeMode", 'i', 0, 2 },
        { "interface", "accentColor", "theme", "accentColorName", 's', 0, 0 },
        { "interface", "density", "theme", "density", 'i', 0, 2 },
        { "interface", "textScale", "theme", "textScale", 'd', 0.85, 1.4 },
        { "interface", "overlayWidth", "theme", "overlayWidth", 'd', 1.5, 4.0 },
        { "interface", "overlayAlpha", "theme", "overlayAlpha", 'd', 0.5, 1.0 },
        // Chaperone
        { "chaperone",
          "boundsVisibility",
          "chaperone",
          "boundsVisibility",
          'd',
          0.3,
          1.0 },
        { "chaperone",
          "fadeDistance",
          "chaperone",
          "fadeDistance",
          'd',
          0.0,
          2.0 },
        { "chaperone", "centerMarker", "chaperone", "centerMarker", 'b', 0, 1 },
        { "chaperone", "forceBounds", "chaperone", "forceBounds", 'b', 0, 1 },
        // Locomotion
        { "playspace",
          "snapTurnAngle",
          "moveCenter",
          "snapTurnAngle",
          'i',
          100,
          18000 },
        { "playspace",
          "smoothTurnRate",
          "moveCenter",
          "smoothTurnRate",
          'i',
          5,
          500 },
        { "playspace",
          "dragComfortFactor",
          "moveCenter",
          "dragComfortFactor",
          'i',
          0,
          10 },
        { "playspace",
          "turnComfortFactor",
          "moveCenter",
          "turnComfortFactor",
          'i',
          0,
          10 },
        { "playspace",
          "frictionPercent",
          "moveCenter",
          "frictionPercent",
          'i',
          0,
          100 },
        { "playspace",
          "gravityStrength",
          "moveCenter",
          "gravityStrength",
          'd',
          0.0,
          30.0 },
    };
    return fields;
}

QVariant sanitizeProfileValue( const ProfileField& field,
                               const QVariant& value )
{
    switch ( field.type )
    {
    case 'b':
        if ( value.typeId() == QMetaType::Bool || value.canConvert<bool>() )
        {
            return value.toBool();
        }
        return {};
    case 'i':
    {
        bool ok = false;
        const double d = value.toDouble( &ok );
        if ( !ok || !std::isfinite( d ) )
        {
            return {};
        }
        return static_cast<int>(
            std::lround( std::clamp( d, field.min, field.max ) ) );
    }
    case 'd':
    {
        bool ok = false;
        const double d = value.toDouble( &ok );
        if ( !ok || !std::isfinite( d ) )
        {
            return {};
        }
        return std::clamp( d, field.min, field.max );
    }
    case 's':
    {
        const auto s = value.toString().trimmed();
        // Only colour strings are stored as text today.
        if ( !QColor::isValidColorName( s ) )
        {
            return {};
        }
        return QColor( s ).name();
    }
    default:
        return {};
    }
}

QJsonObject sanitizeProfile( const QJsonObject& profile )
{
    QJsonObject out;
    out["id"] = cleanProfileText( profile.value( "id" ).toString(), 64 );
    out["name"] = cleanProfileText( profile.value( "name" ).toString(),
                                    profile_rules::k_maxNameLength );
    out["description"]
        = cleanProfileText( profile.value( "description" ).toString(),
                            profile_rules::k_maxDescriptionLength );
    const auto category = profile.value( "category" ).toString();
    out["category"] = profile_rules::categories().contains( category )
                          ? category
                          : QStringLiteral( "custom" );
    out["builtin"] = profile.value( "builtin" ).toBool( false );
    out["version"] = profile_rules::k_formatVersion;
    if ( profile.contains( "modified" ) )
    {
        out["modified"] = profile.value( "modified" ).toString().left( 32 );
    }

    const auto inSettings = profile.value( "settings" ).toObject();
    QJsonObject settingsOut;
    for ( const auto& f : profileFields() )
    {
        const auto section = inSettings.value( f.section ).toObject();
        if ( !section.contains( f.key ) )
        {
            continue;
        }
        const auto v
            = sanitizeProfileValue( f, section.value( f.key ).toVariant() );
        if ( !v.isValid() )
        {
            continue;
        }
        auto sectionOut = settingsOut.value( f.section ).toObject();
        sectionOut[f.key] = QJsonValue::fromVariant( v );
        settingsOut[f.section] = sectionOut;
    }
    // Refresh rate: a number in Hz or "max". Only applied when the headset
    // offers it.
    const auto display = inSettings.value( "display" ).toObject();
    if ( display.contains( "refreshRate" ) )
    {
        const auto rr = display.value( "refreshRate" );
        if ( rr.isString() && rr.toString() == QLatin1String( "max" ) )
        {
            settingsOut["display"] = QJsonObject{ { "refreshRate", "max" } };
        }
        else if ( rr.isDouble() && rr.toDouble() >= 20.0
                  && rr.toDouble() <= 500.0 )
        {
            settingsOut["display"]
                = QJsonObject{ { "refreshRate", rr.toDouble() } };
        }
    }
    // Links to the existing per-tab profiles, by name.
    const auto links = inSettings.value( "links" ).toObject();
    QJsonObject linksOut;
    for ( const auto* key :
          { "videoProfile", "chaperoneProfile", "audioProfile" } )
    {
        const auto name = cleanProfileText( links.value( key ).toString(), 64 );
        if ( !name.isEmpty() )
        {
            linksOut[key] = name;
        }
    }
    if ( !linksOut.isEmpty() )
    {
        settingsOut["links"] = linksOut;
    }
    out["settings"] = settingsOut;
    return out;
}

QJsonArray ProfilesTabController::builtinProfiles()
{
    auto make = []( const char* id,
                    const QString& name,
                    const QString& description,
                    const char* category,
                    const QJsonObject& settingsObj )
    {
        return QJsonObject{ { "id", id },
                            { "name", name },
                            { "description", description },
                            { "category", category },
                            { "builtin", true },
                            { "settings", settingsObj } };
    };
    QJsonArray a;
    a.append( make(
        "builtin-gaming",
        QCoreApplication::translate( "advsettings::ProfilesTabController",
                                     "Gaming" ),
        QCoreApplication::translate(
            "advsettings::ProfilesTabController",
            "Highest refresh rate the headset offers, native resolution and "
            "motion smoothing as a safety net." ),
        "gaming",
        QJsonObject{
            { "performance",
              QJsonObject{ { "supersampleOverride", true },
                           { "superSampling", 1.0 },
                           { "motionSmoothing", true },
                           { "supersampleFiltering", true } } },
            { "display", QJsonObject{ { "refreshRate", "max" } } },
            { "chaperone",
              QJsonObject{ { "fadeDistance", 0.7 },
                           { "forceBounds", false } } },
        } ) );
    a.append( make(
        "builtin-simulation",
        QCoreApplication::translate( "advsettings::ProfilesTabController",
                                     "Simulation" ),
        QCoreApplication::translate(
            "advsettings::ProfilesTabController",
            "Sharper cockpit instruments with a higher render resolution, "
            "motion smoothing on, discreet chaperone for seated play." ),
        "simulation",
        QJsonObject{
            { "performance",
              QJsonObject{ { "supersampleOverride", true },
                           { "superSampling", 1.3 },
                           { "motionSmoothing", true },
                           { "supersampleFiltering", true } } },
            { "chaperone",
              QJsonObject{ { "fadeDistance", 0.3 },
                           { "boundsVisibility", 0.4 },
                           { "forceBounds", false } } },
        } ) );
    a.append(
        make( "builtin-social",
              QCoreApplication::translate( "advsettings::ProfilesTabController",
                                           "VRChat & social" ),
              QCoreApplication::translate(
                  "advsettings::ProfilesTabController",
                  "Native resolution for crowded worlds, motion smoothing on, "
                  "comfortable smooth turning for long sessions." ),
              "social",
              QJsonObject{
                  { "performance",
                    QJsonObject{ { "supersampleOverride", true },
                                 { "superSampling", 1.0 },
                                 { "motionSmoothing", true },
                                 { "supersampleFiltering", true } } },
                  { "chaperone", QJsonObject{ { "fadeDistance", 0.5 } } },
                  { "playspace", QJsonObject{ { "smoothTurnRate", 100 } } },
              } ) );
    a.append(
        make( "builtin-general",
              QCoreApplication::translate( "advsettings::ProfilesTabController",
                                           "General use" ),
              QCoreApplication::translate(
                  "advsettings::ProfilesTabController",
                  "Lets SteamVR pick the render resolution for your GPU, with "
                  "motion smoothing on. A safe default for everything." ),
              "general",
              QJsonObject{
                  { "performance",
                    QJsonObject{ { "supersampleOverride", false },
                                 { "motionSmoothing", true },
                                 { "supersampleFiltering", true } } },
                  { "chaperone", QJsonObject{ { "fadeDistance", 0.7 } } },
              } ) );
    return a;
}

QString profileExportFileName( const QString& folder,
                               const QString& name,
                               const QString& id )
{
    QString base = name;
    base.replace( QRegularExpression( "[^\\p{L}\\p{N} _-]" ), "_" );
    base = base.trimmed();
    for ( int i = 1;; ++i )
    {
        const auto fileName
            = ( i == 1 ? base : base + " " + QString::number( i ) )
              + profile_rules::k_exchangeSuffix;
        QFile f( folder + "/" + fileName );
        if ( !f.exists() )
        {
            return fileName;
        }
        if ( f.open( QIODevice::ReadOnly )
             && QJsonDocument::fromJson( f.readAll() )
                        .object()
                        .value( "id" )
                        .toString()
                    == id )
        {
            return fileName;
        }
    }
}

} // namespace advsettings
