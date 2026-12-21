#include "perf_catalogue.h"
#include "json_file.h"
#include "perf_constants.h"
#include "perf_text.h"
#include <QDir>
#include <algorithm>
#include <cmath>

namespace vrchat_performance
{
namespace
{
    using Values = QVector<QJsonValue>;

    // Always the same value, whatever is there now.
    Wanted fixed( const Target& target, const QJsonValue& value )
    {
        return { target, [value]( const QJsonValue& ) { return value; } };
    }

    Target registry( const RegistryName& entry )
    {
        return { Kind::Registry, entry.path, entry.name };
    }

    Target power( const QString& scheme, const char* setting )
    {
        return { Kind::PowerValue, scheme, setting };
    }

    QString onOff( bool on )
    {
        return on ? PerfText::tr( "On" ) : PerfText::tr( "Off" );
    }

    // "Not set" for an absent value, otherwise what the function says.
    template <typename F> auto described( F words )
    {
        return [words]( const Values& values ) -> QString
        {
            if ( values.isEmpty() || values.first().isNull() )
            {
                return PerfText::tr( "Not set" );
            }
            return words( values );
        };
    }

    QString percent( const QJsonValue& value )
    {
        return PerfText::tr( "%1 %" ).arg( value.toInteger() );
    }

    void addPower( QVector<Setting>* list,
                   const Detection& machine,
                   const QString& scheme )
    {
        const QString dualCcd = PerfText::tr(
            "This Ryzen has V-Cache on only one of its two core groups. "
            "Windows has to be able to park the other one, so this setting "
            "would lower the frame rate." );
        const auto ultimate = ultimatePlanGuid( machine );

        Setting s;
        s.block = "power";
        s.id = "ultimate-plan";
        s.title = PerfText::tr( "Ultimate Performance power plan" );
        s.description = PerfText::tr( "Keeps Windows from slowing the "
                                      "processor down between two frames." );
        s.details = PerfText::tr(
            "Windows hides this plan, so the module adds one copy of it and "
            "reuses that copy afterwards. The PC uses more power when idle." );
        s.impact = PerfText::tr( "Latency, small FPS gain" );
        s.inSafePreset = true;
        s.targetText = PerfText::tr( "Ultimate Performance" );
        s.notApplicable = machine.dualCcdX3d ? dualCcd : QString();
        if ( machine.ultimatePlan.isEmpty() )
        {
            s.wanted.append(
                fixed( { Kind::PowerScheme, k_ownUltimatePlan, {} }, true ) );
        }
        s.wanted.append( fixed( { Kind::PowerActive, {}, {} }, ultimate ) );
        const auto planName = machine.activePlanName;
        const auto plan = machine.activePlan;
        const auto describePlan = [planName, plan]( const Values& values )
        {
            const auto guid = values.last().toString();
            return guid == plan && !planName.isEmpty() ? planName : guid;
        };
        s.describe = describePlan;
        list->append( s );

        s = {};
        s.block = "power";
        s.id = "ryzen-plan";
        s.title = PerfText::tr( "AMD Ryzen Balanced power plan" );
        s.description = PerfText::tr(
            "Alternative to Ultimate Performance for X3D processors." );
        s.details = PerfText::tr(
            "Installed by some versions of the AMD chipset driver. Only one "
            "power plan is active at a time, so this replaces Ultimate "
            "Performance. Compare both in your usual worlds." );
        s.impact = PerfText::tr( "Latency, depends on the processor" );
        s.inMaxPreset = false;
        s.targetText = PerfText::tr( "AMD Ryzen Balanced" );
        s.notApplicable
            = !machine.x3d ? PerfText::tr( "Only for AMD X3D processors." )
              : !machine.ryzenPlan
                  ? PerfText::tr(
                        "The AMD chipset driver didn't install this plan." )
                  : QString();
        s.wanted.append(
            fixed( { Kind::PowerActive, {}, {} }, k_ryzenBalancedPlan ) );
        s.describe = describePlan;
        list->append( s );

        s = {};
        s.block = "power";
        s.id = "processor-state";
        s.title = PerfText::tr( "Processor at full speed" );
        s.description = PerfText::tr(
            "Minimum and maximum processor state at 100 % on mains power." );
        s.details = PerfText::tr( "The processor no longer drops its clock "
                                  "when the load falls. It runs warmer and "
                                  "uses more power when idle." );
        s.impact = PerfText::tr( "Latency, steadier frame times" );
        s.inSafePreset = true;
        s.targetText = PerfText::tr( "100 % to 100 %" );
        s.wanted = { fixed( power( scheme, k_procMin ), 100 ),
                     fixed( power( scheme, k_procMax ), 100 ) };
        s.describe = described(
            []( const Values& v )
            {
                return PerfText::tr( "%1 % to %2 %" )
                    .arg( v[0].toInteger() )
                    .arg( v[1].toInteger() );
            } );
        list->append( s );

        s = {};
        s.block = "power";
        s.id = "boost-mode";
        s.title = PerfText::tr( "Aggressive processor boost" );
        s.description
            = PerfText::tr( "Asks for the highest boost clock right away." );
        s.details = PerfText::tr(
            "VRChat is limited by one main thread, which follows the boost "
            "clock. Many processors already boost this way by themselves, so "
            "the gain can be nil." );
        s.impact = PerfText::tr( "FPS, small" );
        s.inSafePreset = true;
        s.targetText = PerfText::tr( "Aggressive" );
        s.wanted = { fixed( power( scheme, k_boostMode ), 2 ) };
        s.describe = described(
            []( const Values& v )
            {
                switch ( v[0].toInteger() )
                {
                case 0:
                    return PerfText::tr( "Disabled" );
                case 1:
                    return PerfText::tr( "Enabled" );
                case 2:
                    return PerfText::tr( "Aggressive" );
                default:
                    return PerfText::tr( "Mode %1" ).arg( v[0].toInteger() );
                }
            } );
        list->append( s );

        s = {};
        s.block = "power";
        s.id = "core-parking";
        s.title = PerfText::tr( "Keep every core awake" );
        s.description = PerfText::tr( "Turns off core parking." );
        s.details = PerfText::tr( "Waking a parked core takes time and can "
                                  "show up as a short stutter." );
        s.impact = PerfText::tr( "Latency, fewer stutters" );
        s.inSafePreset = true;
        s.targetText = PerfText::tr( "%1 %" ).arg( 100 );
        s.notApplicable = machine.dualCcdX3d ? dualCcd : QString();
        s.wanted = { fixed( power( scheme, k_coreParking ), 100 ) };
        s.describe
            = described( []( const Values& v ) { return percent( v[0] ); } );
        list->append( s );

        s = {};
        s.block = "power";
        s.id = "usb-suspend";
        s.title = PerfText::tr( "USB selective suspend off" );
        s.description = PerfText::tr(
            "Keeps dongles, base station receivers and trackers awake." );
        s.details = PerfText::tr(
            "Doesn't change the frame rate. It avoids tracker or dongle "
            "dropouts caused by a USB port going to sleep." );
        s.impact = PerfText::tr( "Tracking stability" );
        s.inSafePreset = true;
        s.targetText = onOff( false );
        s.wanted = { fixed( power( scheme, k_usbSuspend ), 0 ) };
        s.describe = described( []( const Values& v )
                                { return onOff( v[0].toInteger() != 0 ); } );
        list->append( s );

        s = {};
        s.block = "power";
        s.id = "pcie-link-state";
        s.title = PerfText::tr( "PCI Express power saving off" );
        s.description = PerfText::tr(
            "The link to the graphics card stays at full speed." );
        s.details = PerfText::tr( "Avoids the short delay when the link wakes "
                                  "up. The average frame rate stays the "
                                  "same." );
        s.impact = PerfText::tr( "Latency, small" );
        s.inSafePreset = true;
        s.targetText = onOff( false );
        s.wanted = { fixed( power( scheme, k_pcieLinkState ), 0 ) };
        s.describe = described(
            []( const Values& v )
            {
                return v[0].toInteger() == 0   ? onOff( false )
                       : v[0].toInteger() == 1 ? PerfText::tr( "Moderate" )
                                               : PerfText::tr( "Maximum" );
            } );
        list->append( s );

        s = {};
        s.block = "power";
        s.id = "wifi-power";
        s.title = PerfText::tr( "Wi-Fi power saving off" );
        s.description
            = PerfText::tr( "The wireless adapter stays at full performance." );
        s.details = PerfText::tr(
            "Useful when the PC hosts the Wi-Fi of the headset or is itself "
            "on Wi-Fi. A cable between the PC and the router is still "
            "better." );
        s.impact = PerfText::tr( "Streaming latency" );
        s.inSafePreset = true;
        s.targetText = PerfText::tr( "Maximum performance" );
        s.notApplicable = machine.wifiAdapter
                              ? QString()
                              : PerfText::tr( "This PC has no Wi-Fi adapter." );
        s.wanted = { fixed( power( scheme, k_wifiSaving ), 0 ) };
        s.describe = described(
            []( const Values& v )
            {
                return v[0].toInteger() == 0
                           ? PerfText::tr( "Maximum performance" )
                           : PerfText::tr( "Power saving" );
            } );
        list->append( s );

        s = {};
        s.block = "power";
        s.id = "gpu-scheduling";
        s.title = PerfText::tr( "Hardware-accelerated GPU scheduling" );
        s.description = PerfText::tr(
            "The graphics card manages its own queue instead of Windows." );
        s.details = PerfText::tr(
            "Takes a little work off the processor. The effect depends on the "
            "driver: if SteamVR stutters more afterwards, turn it off." );
        s.impact = PerfText::tr( "Latency, small" );
        s.risk = Risk::Moderate;
        s.inSafePreset = true;
        s.restart = true;
        s.targetText = onOff( true );
        s.notApplicable = machine.build > 0 && machine.build < 19041
                              ? PerfText::tr( "Needs Windows 10 2004 or "
                                              "later." )
                              : QString();
        s.wanted = { fixed( registry( k_hags ), 2 ) };
        s.describe = described( []( const Values& v )
                                { return onOff( v[0].toInteger() == 2 ); } );
        list->append( s );

        s = {};
        s.block = "power";
        s.id = "game-mode";
        s.title = PerfText::tr( "Windows Game Mode" );
        s.description = PerfText::tr(
            "Holds back updates and background work while a game runs." );
        s.details = PerfText::tr( "Windows turns this on by default. The "
                                  "module makes sure it is." );
        s.impact = PerfText::tr( "Fewer stutters" );
        s.inSafePreset = true;
        s.targetText = onOff( true );
        s.wanted = { fixed( registry( k_gameMode ), 1 ) };
        s.describe = described( []( const Values& v )
                                { return onOff( v[0].toInteger() != 0 ); } );
        list->append( s );

        s = {};
        s.block = "power";
        s.id = "power-throttling";
        s.title = PerfText::tr( "Power throttling off" );
        s.description = PerfText::tr( "Windows no longer slows down programs "
                                      "it considers in the background." );
        s.details = PerfText::tr(
            "In VR the game window often isn't in front, and streaming apps "
            "run in the background. This keeps them at full speed." );
        s.impact = PerfText::tr( "Latency, small" );
        s.inSafePreset = true;
        s.restart = true;
        s.targetText = PerfText::tr( "Throttling off" );
        s.wanted = { fixed( registry( k_powerThrottling ), 1 ) };
        s.describe = described(
            []( const Values& v )
            {
                return v[0].toInteger() == 1 ? PerfText::tr( "Throttling off" )
                                             : PerfText::tr( "Throttling on" );
            } );
        list->append( s );

        s = {};
        s.block = "power";
        s.id = "game-dvr";
        s.title = PerfText::tr( "Background game recording off" );
        s.description
            = PerfText::tr( "Turns off the captures of the Xbox Game Bar." );
        s.details
            = PerfText::tr( "Frees the video encoder, which also streams to "
                            "your headset. Win+Alt+R no longer records." );
        s.impact = PerfText::tr( "FPS, small" );
        s.inSafePreset = true;
        s.targetText = onOff( false );
        s.wanted = { fixed( registry( k_gameDvr ), 0 ),
                     fixed( registry( k_appCapture ), 0 ) };
        s.describe = []( const Values& v )
        {
            // Both are on until somebody turns them off.
            return onOff( v[0].toInteger( 1 ) != 0
                          || v[1].toInteger( 1 ) != 0 );
        };
        list->append( s );

        s = {};
        s.block = "power";
        s.id = "dedicated-gpu";
        s.title = PerfText::tr( "VR on the dedicated graphics card" );
        s.description = PerfText::tr(
            "VRChat and SteamVR never start on the integrated graphics." );
        s.details = PerfText::tr(
            "Same choice as Settings > System > Display > Graphics in "
            "Windows. Changes nothing if they already use the right card." );
        s.impact = PerfText::tr( "FPS, large if the wrong card was used" );
        s.inSafePreset = true;
        s.targetText = PerfText::tr( "High performance" );
        const bool dedicated
            = std::any_of( machine.gpus.begin(),
                           machine.gpus.end(),
                           []( const GpuInfo& g ) { return !g.integrated; } );
        for ( const auto& exe : { machine.vrchatExe,
                                  machine.vrserverExe,
                                  machine.vrcompositorExe } )
        {
            if ( !exe.isEmpty() )
            {
                s.wanted.append(
                    { { Kind::Registry,
                        k_gpuPreferences,
                        QDir::toNativeSeparators( exe ) },
                      []( const QJsonValue& now )
                      { return withGpuPreference( now.toString(), 2 ); } } );
            }
        }
        s.notApplicable
            = !( machine.igpu && dedicated )
                  ? PerfText::tr( "Only one graphics card is active, Windows "
                                  "can't pick the wrong one." )
              : s.wanted.isEmpty()
                  ? PerfText::tr( "Neither VRChat nor SteamVR was found." )
                  : QString();
        s.describe = []( const Values& v )
        {
            const bool all = std::all_of(
                v.begin(),
                v.end(),
                []( const QJsonValue& x )
                { return x.toString().contains( "GpuPreference=2" ); } );
            return all ? PerfText::tr( "High performance" )
                       : PerfText::tr( "Windows decides" );
        };
        list->append( s );
    }

    void addNvidia( QVector<Setting>* list, const Detection& machine )
    {
        const QString missing
            = !machine.nvidia ? PerfText::tr( "No NVIDIA graphics card." )
              : !machine.nvapi
                  ? PerfText::tr( "The NVIDIA driver interface isn't "
                                  "available. Set this in the NVIDIA Control "
                                  "Panel instead." )
                  : QString();
        const auto add = [&]( const char* id,
                              const QString& title,
                              const QString& description,
                              const QString& details,
                              const QString& impact,
                              const char* setting,
                              double value,
                              const QString& targetText )
        {
            Setting s;
            s.block = "nvidia";
            s.id = id;
            s.title = title;
            s.description = description;
            s.details = details;
            s.impact = impact;
            s.inSafePreset = true;
            s.targetText = targetText;
            s.notApplicable = missing;
            s.wanted = { fixed( { Kind::NvProfile, {}, {} }, true ),
                         fixed( { Kind::NvSetting, {}, setting }, value ) };
            s.describe = [value, targetText]( const Values& v )
            {
                return v.last().isNull() ? PerfText::tr( "Driver default" )
                       : sameValue( v.last(), value )
                           ? targetText
                           : QString( "0x%1" ).arg( v.last().toInteger(),
                                                    8,
                                                    16,
                                                    QLatin1Char( '0' ) );
            };
            list->append( s );
        };
        add( "nvidia-power",
             PerfText::tr( "Prefer maximum performance" ),
             PerfText::tr( "The card keeps its 3D clocks while VRChat runs." ),
             PerfText::tr(
                 "VRChat often waits for the processor. Without this the "
                 "driver can lower the clocks in the meantime, which makes "
                 "frame times uneven. Only applies to VRChat." ),
             PerfText::tr( "Steadier frame times" ),
             k_nvPowerMode,
             k_nvPowerPreferMax,
             PerfText::tr( "Maximum performance" ) );
        add( "nvidia-vsync",
             PerfText::tr( "Vertical sync off" ),
             PerfText::tr( "The desktop window no longer holds VRChat back." ),
             PerfText::tr( "The headset has its own synchronization, handled "
                           "by SteamVR. That one stays on." ),
             PerfText::tr( "Latency" ),
             k_nvVsync,
             k_nvVsyncForceOff,
             PerfText::tr( "Force off" ) );
        add( "nvidia-texture",
             PerfText::tr( "High quality texture filtering" ),
             PerfText::tr( "Cleaner textures in the distance and at an "
                           "angle." ),
             PerfText::tr( "Turns off the driver's filtering shortcuts. The "
                           "cost is very low on a recent card." ),
             PerfText::tr( "Sharpness" ),
             k_nvTextureQuality,
             k_nvTextureHighQuality,
             PerfText::tr( "High quality" ) );
    }

    void addVrchat( QVector<Setting>* list,
                    const Detection& machine,
                    const Options& options,
                    const QString& optionsFile )
    {
        const bool installed = !machine.vrchatExe.isEmpty();
        const QString missing
            = installed ? QString()
                        : PerfText::tr( "VRChat wasn't found on this PC." );
        const auto config = machine.vrchatConfig;

        Setting s;
        s.block = "vrchat";
        s.id = "vrchat-cache";
        s.title = PerfText::tr( "Larger VRChat cache" );
        s.description = PerfText::tr(
            "Avatars and worlds you already saw aren't downloaded again." );
        s.details = PerfText::tr(
            "Written to VRChat's own config.json. Shortens loading, doesn't "
            "raise the frame rate. VRChat's minimum and default are 30 GB "
            "and 30 days." );
        s.impact = PerfText::tr( "Loading times" );
        s.inSafePreset = true;
        const int size = std::clamp(
            options.cacheSizeGb,
            k_vrchatCacheMin,
            std::max( k_vrchatCacheMin, maxCacheSizeGb( machine ) ) );
        const int days = std::max( options.cacheExpiryDays, k_vrchatCacheMin );
        s.targetText = PerfText::tr( "%1 GB, %2 days" ).arg( size ).arg( days );
        s.notApplicable
            = !missing.isEmpty() ? missing
              : maxCacheSizeGb( machine ) < k_vrchatCacheMin
                  ? PerfText::tr( "Less than 30 GB is free on the drive of "
                                  "the VRChat cache." )
                  : QString();
        s.wanted = { fixed( { Kind::JsonFile, config, {} }, true ),
                     fixed( { Kind::JsonKey, config, "cache_size" }, size ),
                     fixed( { Kind::JsonKey, config, "cache_expiry_delay" },
                            days ) };
        s.describe = []( const Values& v )
        {
            return PerfText::tr( "%1 GB, %2 days" )
                .arg( v[1].toInteger( k_vrchatCacheMin ) )
                .arg( v[2].toInteger( k_vrchatCacheMin ) );
        };
        list->append( s );

        s = {};
        s.block = "vrchat";
        s.id = "vrchat-priority";
        s.title = PerfText::tr( "High priority for VRChat" );
        s.description = PerfText::tr( "Sets VRChat to High when it starts, "
                                      "never to Realtime." );
        s.details = PerfText::tr(
            "Works while Advanced Settings is open. Easy Anti-Cheat can "
            "refuse the change; the log says so and nothing is forced. In "
            "that case use VRChat's own launch option below. Only helps when "
            "other programs compete for the processor." );
        s.impact = PerfText::tr( "Fewer stutters under load" );
        s.targetText = PerfText::tr( "High" );
        s.notApplicable = missing;
        s.wanted = { fixed( { Kind::JsonFile, optionsFile, {} }, true ),
                     fixed( { Kind::JsonKey, optionsFile, k_optionPriority },
                            true ) };
        s.describe = []( const Values& v )
        {
            return v.last().toBool() ? PerfText::tr( "High" )
                                     : PerfText::tr( "Normal" );
        };
        list->append( s );
    }

    void addSteamVr( QVector<Setting>* list,
                     const Detection& machine,
                     const Options& options )
    {
        const auto file = machine.steamVrSettings;
        const auto defaults = machine.steamVrDefaults;
        const auto makeWanted
            = [file, defaults]( const QString& key, const QJsonValue& value )
        {
            const auto shipped = defaults.contains( key )
                                     ? defaults[key]
                                     : QJsonValue( QJsonValue::Null );
            return Wanted{
                { Kind::JsonKey, file, "steamvr/" + key },
                // SteamVR only stores what differs from its defaults.
                [value, shipped]( const QJsonValue& now )
                {
                    return now.isNull() && sameValue( shipped, value )
                               ? QJsonValue( QJsonValue::Null )
                               : value;
                }
            };
        };
        const auto reason = [&]( const QStringList& keys ) -> QString
        {
            if ( file.isEmpty() )
            {
                return PerfText::tr( "SteamVR's settings file wasn't found." );
            }
            for ( const auto& key : keys )
            {
                if ( !defaults.contains( key )
                     && !machine.steamVrUserKeys.contains( key ) )
                {
                    return PerfText::tr( "This SteamVR version doesn't have "
                                         "the \"%1\" setting." )
                        .arg( key );
                }
            }
            return {};
        };
        const auto addSwitch = [&]( const char* id,
                                    const QString& title,
                                    const QString& description,
                                    const QString& details,
                                    const QString& impact,
                                    const QString& key,
                                    bool value )
        {
            Setting s;
            s.block = "steamvr";
            s.id = id;
            s.title = title;
            s.description = description;
            s.details = details;
            s.impact = impact;
            s.inSafePreset = true;
            s.targetText = onOff( value );
            s.notApplicable = reason( { key } );
            s.blockedBy = { k_steamVrServer, k_steamVrMonitor };
            s.wanted = { makeWanted( key, value ) };
            const bool shipped = defaults[key].toBool();
            s.describe = [shipped]( const Values& v )
            { return onOff( v[0].toBool( shipped ) ); };
            list->append( s );
        };
        addSwitch( "steamvr-motion-smoothing",
                   PerfText::tr( "Motion smoothing off" ),
                   PerfText::tr( "SteamVR no longer halves the frame rate to "
                                 "draw frames in between." ),
                   PerfText::tr(
                       "Removes the wobble around moving avatars. If your PC "
                       "is far below the refresh rate, movement can look less "
                       "smooth." ),
                   PerfText::tr( "Sharpness, latency" ),
                   "motionSmoothing",
                   false );
        addSwitch( "steamvr-interleaved",
                   PerfText::tr( "Interleaved reprojection off" ),
                   PerfText::tr( "SteamVR no longer locks VRChat to half the "
                                 "refresh rate." ),
                   PerfText::tr( "Recent SteamVR versions no longer have this "
                                 "option. It is only written if yours does." ),
                   PerfText::tr( "FPS" ),
                   "allowInterleavedReprojection",
                   false );
        addSwitch( "steamvr-filtering",
                   PerfText::tr( "Advanced supersample filtering" ),
                   PerfText::tr( "Smoother edges when the render resolution "
                                 "is above the panel's." ),
                   PerfText::tr( "Very low cost on the graphics card." ),
                   PerfText::tr( "Sharpness" ),
                   "allowSupersampleFiltering",
                   true );

        Setting s;
        s.block = "steamvr";
        s.id = "steamvr-resolution";
        s.title = PerfText::tr( "Fixed render resolution" );
        s.description
            = PerfText::tr( "SteamVR uses the resolution chosen below instead "
                            "of its automatic value." );
        s.details = PerfText::tr(
            "Raise it only if you already hold your refresh rate. 140 % asks "
            "the graphics card for 40 % more pixels." );
        s.impact = PerfText::tr( "Sharpness, costs FPS above 100 %" );
        s.risk = Risk::Moderate;
        s.targetText = PerfText::tr( "%1 %" ).arg( options.renderScalePercent );
        s.notApplicable
            = reason( { "supersampleManualOverride", "supersampleScale" } );
        s.blockedBy = { k_steamVrServer, k_steamVrMonitor };
        s.wanted = { makeWanted( "supersampleManualOverride", true ),
                     makeWanted( "supersampleScale",
                                 options.renderScalePercent / 100.0 ) };
        const double shippedScale = defaults["supersampleScale"].toDouble( 1 );
        s.describe = [shippedScale]( const Values& v )
        {
            return v[0].toBool() ? PerfText::tr( "%1 %" ).arg( std::lround(
                                       v[1].toDouble( shippedScale ) * 100 ) )
                                 : PerfText::tr( "Automatic" );
        };
        list->append( s );
    }
} // namespace

QString ultimatePlanGuid( const Detection& machine )
{
    return machine.ultimatePlan.isEmpty() ? QString( k_ownUltimatePlan )
                                          : machine.ultimatePlan;
}

int maxCacheSizeGb( const Detection& machine )
{
    return static_cast<int>( std::floor( machine.cacheDriveFreeGb ) );
}

QVector<Setting> buildCatalogue( const Detection& machine,
                                 const Options& options,
                                 const QString& powerScheme,
                                 const QString& optionsFile )
{
    QVector<Setting> list;
    addPower( &list, machine, powerScheme );
    addNvidia( &list, machine );
    addVrchat( &list, machine, options, optionsFile );
    addSteamVr( &list, machine, options );
    return list;
}

QStringList presetIds( const QVector<Setting>& catalogue, bool maximum )
{
    QStringList ids;
    for ( const auto& s : catalogue )
    {
        if ( maximum ? s.inMaxPreset : s.inSafePreset )
        {
            ids.append( s.id );
        }
    }
    return ids;
}

} // namespace vrchat_performance
