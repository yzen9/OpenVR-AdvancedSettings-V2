#include "VRChatTabController.h"
#include "../overlaycontroller.h"
#include "../utils/setup.h"
#include "../vrchat_performance/json_file.h"
#include "../vrchat_performance/perf_catalogue.h"
#include "../vrchat_performance/perf_constants.h"
#include <QClipboard>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QDir>
#include <QGuiApplication>
#include <QProcess>
#include <QThread>
#include <QUrl>
#include <algorithm>

// application namespace
namespace advsettings
{
using namespace vrchat_performance;

namespace
{
    constexpr int k_logCapacity = 300;
    constexpr int k_priorityIntervalMs = 10000;
    // Thresholds of the alerts, in percent
    constexpr double k_backgroundLoadLimit = 25.0;
    constexpr double k_memoryLimit = 80.0;
#ifdef Q_OS_WIN
    // CREATE_BREAKAWAY_FROM_JOB, without pulling Windows.h into this file
    constexpr unsigned long k_breakawayFromJob = 0x01000000;
#endif

    QString statusName( Status status )
    {
        switch ( status )
        {
        case Status::Applied:
            return "applied";
        case Status::NotApplied:
            return "notApplied";
        case Status::NotApplicable:
            return "notApplicable";
        case Status::Unverified:
            return "unverified";
        }
        return {};
    }

    QVariantMap row( const QString& label,
                     const QString& value,
                     const QString& status = {} )
    {
        return { { "label", label }, { "value", value }, { "status", status } };
    }
} // namespace

VRChatTabController::VRChatTabController( QObject* parent ) : QObject( parent )
{
}

VRChatTabController::~VRChatTabController()
{
    if ( m_worker )
    {
        m_worker->wait();
        delete m_worker;
    }
}

void VRChatTabController::initStage2( OverlayController* parent )
{
    if ( !supported() )
    {
        return;
    }
    m_session = std::make_unique<Session>( logDirectory() );
    m_session->onLog = [this]( const LogEntry& entry )
    {
        QMetaObject::invokeMethod(
            this, [this, entry]() { addLog( entry ); }, Qt::AutoConnection );
    };
    m_session->onProgress = [this]( double value )
    {
        QMetaObject::invokeMethod(
            this,
            [this, value]()
            {
                m_progress = value;
                emit progressChanged();
            },
            Qt::AutoConnection );
    };
    m_session->onStep = [this]( const QString& text )
    {
        QMetaObject::invokeMethod(
            this,
            [this, text]()
            {
                m_progressText = text;
                emit progressChanged();
            },
            Qt::AutoConnection );
    };

    const auto file = m_session->optionsFile();
    m_options = loadOptions( file );
    QJsonObject saved;
    bool exists = false;
    QString error;
    readJsonFile( file, &saved, &exists, &error );
    m_preset = std::clamp( saved["preset"].toInt(), 0, 1 );
    m_restorePoint = saved["restorePoint"].toBool();
    m_state.highPriority = saved[k_optionPriority].toBool();

    for ( const auto& entry : m_session->recentLog( k_logCapacity ) )
    {
        addLog( entry );
    }

    connect( parent,
             &OverlayController::languageChanged,
             this,
             [this]()
             {
                 if ( m_ready )
                 {
                     refresh( false );
                 }
             } );
    connect( &m_priorityTimer,
             &QTimer::timeout,
             this,
             &VRChatTabController::checkPriority );
    m_priorityTimer.start( k_priorityIntervalMs );
}

// --------------------------------------------------------------- operations

bool VRChatTabController::run( std::function<void()> work,
                               std::function<void()> done,
                               bool quiet )
{
    if ( !m_session )
    {
        return false;
    }
    if ( m_worker )
    {
        // A background check is running: the user's operation follows it.
        // Another background check is simply dropped.
        if ( quiet || m_pending )
        {
            return false;
        }
        m_pending = [this, work, done]() { run( work, done, false ); };
        m_busy = true;
        emit busyChanged();
        return true;
    }
    if ( !quiet )
    {
        m_busy = true;
        m_progress = 0;
        m_progressText.clear();
        emit busyChanged();
        emit progressChanged();
    }
    m_worker = QThread::create( work );
    connect( m_worker,
             &QThread::finished,
             this,
             [this, done]()
             {
                 m_worker->deleteLater();
                 m_worker = nullptr;
                 m_state = m_next;
                 m_ready = true;
                 if ( m_busy )
                 {
                     m_busy = false;
                     emit busyChanged();
                 }
                 done();
                 emit stateChanged();
                 if ( m_pending )
                 {
                     const auto next = std::move( m_pending );
                     m_pending = nullptr;
                     next();
                 }
             } );
    m_worker->start();
    return true;
}

void VRChatTabController::takeSnapshot( bool full )
{
    m_next = m_session->snapshot( m_options, full );
}

void VRChatTabController::refresh( bool full )
{
    const bool first = !m_ready;
    run( [this, full, first]() { takeSnapshot( full || first ); },
         [this, first]()
         {
             // Never propose a smaller cache than the one already set
             if ( first )
             {
                 const auto file = m_state.machine.vrchatConfig;
                 QJsonObject config;
                 bool exists = false;
                 QString error;
                 readJsonFile( file, &config, &exists, &error );
                 m_options.cacheSizeGb = std::max(
                     m_options.cacheSizeGb, config["cache_size"].toInt() );
                 m_options.cacheExpiryDays
                     = std::max( m_options.cacheExpiryDays,
                                 config["cache_expiry_delay"].toInt() );
                 emit optionsChanged();
             }
         },
         true );
}

void VRChatTabController::apply( const QStringList& ids,
                                 bool dryRun,
                                 bool shaderCache )
{
    Session::Request request;
    request.ids = ids;
    request.options = m_options;
    request.dryRun = dryRun;
    // The restore point belongs to the big button, not to a single switch
    request.restorePoint = m_restorePoint && ids.size() > 1;
    request.clearShaderCache = shaderCache;
    auto results = std::make_shared<Engine::Results>();
    run(
        [this, request, results]()
        {
            *results = m_session->apply( request );
            takeSnapshot( true );
        },
        [this, results, dryRun]()
        {
            const auto count = [&]( Outcome outcome )
            {
                return static_cast<int>(
                    std::count( results->begin(), results->end(), outcome ) );
            };
            const int changed = count( Outcome::Applied );
            if ( dryRun )
            {
                emit notify( tr( "Simulation done, nothing was written. "
                                 "Settings that would change: %1" )
                                 .arg( changed ),
                             0 );
                return;
            }
            for ( const auto& s : m_state.catalogue )
            {
                const auto outcome = results->value( s.id, Outcome::Failed );
                if ( !results->contains( s.id ) )
                {
                    continue;
                }
                m_restartNeeded
                    = m_restartNeeded
                      || ( s.restart && outcome == Outcome::Applied );
                m_steamVrIds.removeAll( s.id );
                if ( outcome == Outcome::Blocked )
                {
                    m_steamVrIds.append( s.id );
                }
            }
            const int failed
                = count( Outcome::Failed ) + count( Outcome::Unverified );
            if ( failed > 0 )
            {
                emit notify( tr( "Applied: %1. Not applied: %2, see the log." )
                                 .arg( changed )
                                 .arg( failed ),
                             2 );
            }
            else if ( !m_steamVrIds.isEmpty() )
            {
                emit notify( tr( "Applied: %1. The SteamVR settings wait for "
                                 "SteamVR to close." )
                                 .arg( changed ),
                             2 );
            }
            else
            {
                emit notify(
                    changed > 0 ? tr( "Applied and checked: %1" ).arg( changed )
                                : tr( "Everything was already set." ),
                    1 );
            }
        } );
}

QStringList VRChatTabController::presetSettings() const
{
    return presetIds( m_state.catalogue, m_preset == 1 );
}

void VRChatTabController::applyPreset()
{
    apply( presetSettings(), false, m_preset == 1 && nvidia() );
}

void VRChatTabController::simulate()
{
    apply( presetSettings(), true, m_preset == 1 && nvidia() );
}

void VRChatTabController::setSettingEnabled( QString id, bool on )
{
    if ( on )
    {
        apply( { id }, false, false );
        return;
    }
    const auto state = m_state.states.value( id );
    if ( m_steamVrIds.removeAll( id ) > 0 && !state.restorable )
    {
        // Was only waiting for SteamVR to close: nothing was written yet
        emit stateChanged();
        return;
    }
    if ( !state.restorable )
    {
        emit notify( tr( "This was already set before you used this page, so "
                         "there is no earlier value to go back to." ),
                     0 );
        return;
    }
    restore( id );
}

void VRChatTabController::restoreAll()
{
    restore( {} );
}

void VRChatTabController::restore( const QString& id )
{
    auto failures = std::make_shared<int>( 0 );
    run(
        [this, id, failures]()
        {
            *failures = m_session->restore( id );
            takeSnapshot( true );
        },
        [this, id, failures]()
        {
            const bool steamVrLeft
                = m_state.machine.steamVrRunning
                  && std::any_of( m_state.catalogue.begin(),
                                  m_state.catalogue.end(),
                                  [&]( const Setting& s )
                                  {
                                      return s.block == "steamvr"
                                             && ( id.isEmpty() || s.id == id )
                                             && m_state.states[s.id].restorable;
                                  } );
            m_steamVrIds.clear();
            m_steamVrRestore = steamVrLeft;
            m_steamVrRestoreId = id;
            m_restartNeeded
                = m_restartNeeded
                  || std::any_of(
                      m_state.catalogue.begin(),
                      m_state.catalogue.end(),
                      [&]( const Setting& s )
                      { return s.restart && ( id.isEmpty() || s.id == id ); } );
            if ( *failures == 0 )
            {
                emit notify( tr( "Previous values are back." ), 1 );
            }
            else if ( steamVrLeft )
            {
                emit notify( tr( "The SteamVR settings wait for SteamVR to "
                                 "close." ),
                             2 );
            }
            else
            {
                emit notify(
                    tr( "Not restored: %1, see the log." ).arg( *failures ),
                    3 );
            }
        } );
}

void VRChatTabController::clearShaderCache()
{
    run(
        [this]()
        {
            m_session->clearCache();
            takeSnapshot( true );
        },
        [this]() { emit notify( tr( "Shader cache cleared." ), 1 ); } );
}

void VRChatTabController::finishWithSteamVrClosed()
{
    QString job;
    if ( m_steamVrRestore )
    {
        job = "restore:" + m_steamVrRestoreId;
    }
    else if ( !m_steamVrIds.isEmpty() )
    {
        job = "apply:" + m_steamVrIds.join( ',' );
    }
    else
    {
        return;
    }
    QProcess process;
    process.setProgram( QCoreApplication::applicationFilePath() );
    process.setArguments( { k_steamVrJobArgument, job } );
#ifdef Q_OS_WIN
    // SteamVR may start overlays in a job that ends with it. Leaving the job
    // keeps the waiting step alive once SteamVR is gone.
    process.setCreateProcessArgumentsModifier(
        []( QProcess::CreateProcessArguments* args )
        { args->flags |= k_breakawayFromJob; } );
    bool started = process.startDetached();
    if ( !started )
    {
        process.setCreateProcessArgumentsModifier( {} );
        started = process.startDetached();
    }
#else
    const bool started = process.startDetached();
#endif
    if ( !started )
    {
        emit notify( tr( "The waiting step couldn't be started." ), 3 );
        return;
    }
    m_steamVrIds.clear();
    m_steamVrRestore = false;
    emit stateChanged();
    if ( closeSteamVr() )
    {
        emit notify( tr( "SteamVR is closing. Its settings are written right "
                         "after." ),
                     0 );
    }
    else
    {
        emit notify( tr( "Close SteamVR yourself within ten minutes. Its "
                         "settings are written right after." ),
                     2 );
    }
}

// Only runs while the user turned the option on. Easy Anti-Cheat may refuse,
// in which case it isn't tried again until VRChat restarts.
void VRChatTabController::checkPriority()
{
    if ( !m_state.highPriority || m_worker )
    {
        return;
    }
    if ( m_priorityReported )
    {
        if ( !SystemPlatform().processRunning( k_vrchatProcess ) )
        {
            m_priorityReported = false;
        }
        return;
    }
    QString error;
    const auto result = raiseVrchatPriority( &error );
    if ( result == PriorityResult::NotRunning )
    {
        return;
    }
    m_priorityReported = true;
    if ( result == PriorityResult::AlreadySet )
    {
        return;
    }
    LogEntry line;
    line.action = "apply";
    line.title = tr( "High priority for VRChat" );
    line.target = "SetPriorityClass VRChat.exe";
    line.after = "HIGH_PRIORITY_CLASS";
    line.ok = result == PriorityResult::Set;
    line.message
        = line.ok ? tr( "VRChat now runs with high priority." )
                  : tr( "Refused, probably by Easy Anti-Cheat. Use the launch "
                        "option of VRChat instead. %1" )
                        .arg( error );
    m_session->log( line );
}

// ------------------------------------------------------------------ options

void VRChatTabController::saveOption( const char* name,
                                      const QJsonValue& value )
{
    if ( m_session )
    {
        vrchat_performance::saveOption( m_session->optionsFile(), name, value );
    }
    emit optionsChanged();
}

void VRChatTabController::setPreset( int value )
{
    if ( value == m_preset || value < 0 || value > 1 || m_busy )
    {
        return;
    }
    m_preset = value;
    saveOption( "preset", value );
    emit stateChanged();
}

void VRChatTabController::setRestorePoint( bool value )
{
    if ( value != m_restorePoint && !m_busy )
    {
        m_restorePoint = value;
        saveOption( "restorePoint", value );
    }
}

void VRChatTabController::setCacheSize( int value )
{
    if ( !m_busy )
    {
        m_options.cacheSizeGb
            = std::clamp( value,
                          k_vrchatCacheMin,
                          std::max( k_vrchatCacheMin, cacheSizeMax() ) );
        saveOption( "cacheSizeGb", m_options.cacheSizeGb );
        refresh( false );
    }
}

void VRChatTabController::setCacheExpiry( int value )
{
    if ( !m_busy )
    {
        m_options.cacheExpiryDays = std::clamp( value, k_vrchatCacheMin, 365 );
        saveOption( "cacheExpiryDays", m_options.cacheExpiryDays );
        refresh( false );
    }
}

void VRChatTabController::setRenderScale( int value )
{
    if ( !m_busy )
    {
        m_options.renderScalePercent = std::clamp( value, 50, 200 );
        saveOption( "renderScalePercent", m_options.renderScalePercent );
        refresh( false );
    }
}

void VRChatTabController::openLogs()
{
    if ( m_session
         && !QDesktopServices::openUrl(
             QUrl::fromLocalFile( m_session->logFile() ) ) )
    {
        QDesktopServices::openUrl( QUrl::fromLocalFile( logDirectory() ) );
    }
}

void VRChatTabController::openBackups()
{
    if ( m_session )
    {
        QDir().mkpath( m_session->backupFolder() );
        QDesktopServices::openUrl(
            QUrl::fromLocalFile( m_session->backupFolder() ) );
    }
}

void VRChatTabController::copyText( QString text )
{
    QGuiApplication::clipboard()->setText( text );
    emit notify( tr( "Copied." ), 1 );
}

void VRChatTabController::addLog( const LogEntry& entry )
{
    m_log.prepend( QVariantMap{ { "time", entry.time.toString( "HH:mm:ss" ) },
                                { "date", entry.time.toString( "yyyy-MM-dd" ) },
                                { "action", entry.action },
                                { "title", entry.title },
                                { "target", entry.target },
                                { "before", entry.before },
                                { "after", entry.after },
                                { "ok", entry.ok },
                                { "message", entry.message } } );
    if ( m_log.size() > k_logCapacity )
    {
        m_log.removeLast();
    }
    emit logChanged();
}

// ------------------------------------------------------------------ readings

bool VRChatTabController::supported() const
{
#ifdef _WIN64
    return true;
#else
    return false;
#endif
}

bool VRChatTabController::ready() const
{
    return m_ready;
}

bool VRChatTabController::busy() const
{
    return m_busy;
}

double VRChatTabController::progress() const
{
    return m_progress;
}

QString VRChatTabController::progressText() const
{
    return m_progressText;
}

QVariantList VRChatTabController::machine() const
{
    QVariantList rows;
    if ( !m_ready )
    {
        return rows;
    }
    const auto& m = m_state.machine;
    const auto missing = tr( "Not found" );
    rows.append( row( tr( "Windows" ),
                      tr( "%1, build %2" ).arg( m.osName ).arg( m.build ) ) );
    rows.append( row( tr( "Administrator rights" ),
                      m.elevated ? tr( "Yes" )
                                 : tr( "Asked when a setting needs them" ) ) );
    rows.append( row( tr( "Power plan" ), m.activePlanName ) );
    rows.append( row( tr( "Processor" ),
                      tr( "%1, %2 cores, %3 threads" )
                          .arg( m.cpuName )
                          .arg( m.cores )
                          .arg( m.threads ) ) );
    for ( const auto& gpu : m.gpus )
    {
        rows.append( row( gpu.integrated ? tr( "Integrated graphics" )
                                         : tr( "Graphics card" ),
                          tr( "%1, driver %2" ).arg( gpu.name, gpu.driver ) ) );
    }
    rows.append( row( tr( "Memory" ),
                      tr( "%1 GB, %2 % used" )
                          .arg( qRound( m.ramTotalGb ) )
                          .arg( qRound( m.ramUsedPercent ) ),
                      m.ramUsedPercent > k_memoryLimit ? "warn" : QString() ) );
    rows.append( row( tr( "Network" ),
                      m.network == "wifi"       ? tr( "Wi-Fi" )
                      : m.network == "ethernet" ? tr( "Ethernet" )
                      : m.networkName.isEmpty() ? tr( "Not connected" )
                                                : m.networkName,
                      m.network == "wifi" ? "warn" : QString() ) );
    const auto path = [&]( const QString& label, const QString& file )
    {
        rows.append(
            row( label,
                 file.isEmpty() ? missing : QDir::toNativeSeparators( file ),
                 file.isEmpty() ? "off" : QString() ) );
    };
    path( "VRChat", m.vrchatExe );
    path( "SteamVR", m.vrserverExe );
    path( "PICO Connect", m.picoFolder );
    return rows;
}

QVariantList VRChatTabController::alerts() const
{
    QVariantList list;
    if ( !m_ready )
    {
        return list;
    }
    const auto& m = m_state.machine;
    const auto add
        = [&]( const char* tone, const QString& title, const QString& text )
    {
        list.append( QVariantMap{
            { "tone", tone }, { "title", title }, { "text", text } } );
    };
    if ( m.network == "wifi" )
    {
        add( "warn",
             tr( "This PC is on Wi-Fi" ),
             tr( "Connect the PC to the router with an Ethernet cable. Only "
                 "the headset should use Wi-Fi." ) );
    }
    if ( m.cpuBackground > k_backgroundLoadLimit )
    {
        QStringList names;
        for ( const auto& p : m.topProcesses )
        {
            if ( p.name.compare( k_vrchatProcess, Qt::CaseInsensitive ) != 0
                 && names.size() < 3 )
            {
                names.append(
                    tr( "%1 (%2 %)" ).arg( p.name ).arg( qRound( p.cpu ) ) );
            }
        }
        add( "warn",
             tr( "Other programs use %1 % of the processor" )
                 .arg( qRound( m.cpuBackground ) ),
             tr( "Mostly %1. Close what you don't need while playing." )
                 .arg( names.join( ", " ) ) );
    }
    if ( m.ramUsedPercent > k_memoryLimit )
    {
        add( "warn",
             tr( "%1 % of the memory is in use" )
                 .arg( qRound( m.ramUsedPercent ) ),
             tr( "VRChat stutters when Windows starts moving memory to the "
                 "disk. Close programs or browser tabs." ) );
    }
    if ( m.igpu && m.gpus.size() > 1 )
    {
        add( "info",
             tr( "Integrated graphics are active" ),
             tr( "Plug your monitors into the graphics card. If nothing uses "
                 "the integrated graphics, you can turn them off in the "
                 "BIOS." ) );
    }
    if ( m.cpuVendor == "AMD" && !m.amdChipsetDriver )
    {
        add( "info",
             tr( "AMD chipset driver not found" ),
             tr( "It handles power management and core parking on Ryzen. It "
                 "can be downloaded from amd.com." ) );
    }
    return list;
}

QVariantList VRChatTabController::topProcesses() const
{
    QVariantList list;
    for ( const auto& p : m_state.machine.topProcesses )
    {
        list.append( QVariantMap{ { "name", p.name }, { "cpu", p.cpu } } );
    }
    return list;
}

QVariantList VRChatTabController::settings() const
{
    QVariantList list;
    const auto preset = presetSettings();
    for ( const auto& s : m_state.catalogue )
    {
        const auto state = m_state.states.value( s.id );
        list.append(
            QVariantMap{ { "id", s.id },
                         { "block", s.block },
                         { "title", s.title },
                         { "description", s.description },
                         { "details", s.details },
                         { "impact", s.impact },
                         { "risk", s.risk == Risk::Safe ? "safe" : "moderate" },
                         { "current", state.current },
                         { "target", s.targetText },
                         { "status", statusName( state.status ) },
                         { "message", state.message },
                         { "restorable", state.restorable },
                         { "restart", s.restart },
                         { "waiting", m_steamVrIds.contains( s.id ) },
                         { "inPreset", preset.contains( s.id ) } } );
    }
    return list;
}

int VRChatTabController::preset() const
{
    return m_preset;
}

int VRChatTabController::cacheSize() const
{
    return m_options.cacheSizeGb;
}

int VRChatTabController::cacheSizeMax() const
{
    return std::clamp(
        maxCacheSizeGb( m_state.machine ), k_vrchatCacheMin, 500 );
}

int VRChatTabController::cacheExpiry() const
{
    return m_options.cacheExpiryDays;
}

int VRChatTabController::renderScale() const
{
    return m_options.renderScalePercent;
}

bool VRChatTabController::restorePoint() const
{
    return m_restorePoint;
}

bool VRChatTabController::canRestore() const
{
    return m_state.canRestore;
}

bool VRChatTabController::restartNeeded() const
{
    return m_restartNeeded;
}

QString VRChatTabController::steamVrPending() const
{
    return m_steamVrRestore ? "restore" : m_steamVrIds.isEmpty() ? "" : "apply";
}

bool VRChatTabController::nvidia() const
{
    return m_state.machine.nvidia;
}

double VRChatTabController::shaderCacheMb() const
{
    return m_state.machine.dxCacheMb;
}

QString VRChatTabController::picoFolder() const
{
    return QDir::toNativeSeparators( m_state.machine.picoFolder );
}

QStringList VRChatTabController::picoFiles() const
{
    return m_state.machine.picoFiles;
}

QVariantList VRChatTabController::log() const
{
    return m_log;
}

} // namespace advsettings
