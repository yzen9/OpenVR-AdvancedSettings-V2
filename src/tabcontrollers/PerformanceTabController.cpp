#include "PerformanceTabController.h"
#include <QtLogging>
#include <QtDebug>
#include <algorithm>
#include <array>
#include <cmath>
#include "../overlaycontroller.h"
#include "../openvr/ovr_application_wrapper.h"
#include "../openvr/ovr_settings_wrapper.h"

// application namespace
namespace advsettings
{
namespace
{
    // Live stats refresh rate: frequent enough to feel live, rare enough to
    // stay invisible in the overlay's CPU budget.
    constexpr qint64 k_statsIntervalMs = 500;
    constexpr qint64 k_displayIntervalMs = 3000;

    constexpr std::array<PerformancePreset, 3> k_presets{ {
        { "performance", true, 0.8f, true, false },
        { "balanced", true, 1.0f, true, true },
        { "quality", true, 1.5f, true, true },
    } };

    QString readTrackedString( vr::TrackedDeviceIndex_t index,
                               vr::ETrackedDeviceProperty prop )
    {
        if ( !vr::VRSystem() )
        {
            return {};
        }
        char buffer[vr::k_unMaxPropertyStringSize];
        vr::ETrackedPropertyError error = vr::TrackedProp_Success;
        vr::VRSystem()->GetStringTrackedDeviceProperty(
            index, prop, buffer, sizeof( buffer ), &error );
        if ( error != vr::TrackedProp_Success )
        {
            return {};
        }
        return QString::fromUtf8( buffer );
    }
} // namespace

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
    w.reprojectionRatio = presents > 0 ? std::min( 1.0,
                                                   static_cast<double>(
                                                       reprojected )
                                                       / presents )
                                       : 0.0;
    if ( submits > 0 )
    {
        const auto n = static_cast<double>( submits );
        w.appCpuMs = std::max(
            0.0,
            ( cur.m_flSumApplicationCPUTimeMS - prev.m_flSumApplicationCPUTimeMS )
                / n );
        w.appGpuMs = std::max(
            0.0,
            ( cur.m_flSumApplicationGPUTimeMS - prev.m_flSumApplicationGPUTimeMS )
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

void PerformanceTabController::initStage2( OverlayController* parent )
{
    m_parent = parent;
    m_sampleTimer.start();
    m_displayTimer.start();
    refreshDisplayInfo();
    updatePresetState();
}

void PerformanceTabController::setGpuName( const QString& name )
{
    if ( m_gpuName != name )
    {
        m_gpuName = name;
        emit displayChanged();
    }
}

void PerformanceTabController::dashboardLoopTick()
{
    if ( m_sampleTimer.elapsed() >= k_statsIntervalMs )
    {
        sampleStats();
    }
    if ( m_displayTimer.elapsed() >= k_displayIntervalMs )
    {
        refreshDisplayInfo();
        updatePresetState();
    }
}

void PerformanceTabController::handleDisplayEvent()
{
    refreshDisplayInfo();
}

void PerformanceTabController::sampleStats()
{
    const double elapsed
        = static_cast<double>( m_sampleTimer.restart() ) / 1000.0;
    if ( !vr::VRCompositor() )
    {
        m_haveLastStats = false;
        m_window = {};
        emit statsUpdated();
        return;
    }

    vr::Compositor_CumulativeStats stats{};
    vr::VRCompositor()->GetCumulativeStats( &stats, sizeof( stats ) );
    if ( m_haveLastStats )
    {
        if ( stats.m_nPid != m_lastStats.m_nPid )
        {
            m_sessionDroppedOffset = stats.m_nNumDroppedFrames;
            m_sessionReprojectedOffset = stats.m_nNumReprojectedFrames;
        }
        m_window = computeFrameStats( m_lastStats, stats, elapsed );
    }
    else
    {
        m_sessionDroppedOffset = stats.m_nNumDroppedFrames;
        m_sessionReprojectedOffset = stats.m_nNumReprojectedFrames;
    }
    m_lastStats = stats;
    m_haveLastStats = true;

    if ( m_window.valid && m_window.appFps > 0.5 )
    {
        m_gpuHistory.push_back( m_window.appGpuMs );
        m_cpuHistory.push_back( m_window.appCpuMs );
        while ( m_gpuHistory.size() > k_historyLength )
        {
            m_gpuHistory.pop_front();
        }
        while ( m_cpuHistory.size() > k_historyLength )
        {
            m_cpuHistory.pop_front();
        }
    }

    const auto appId = QString::fromStdString(
        ovr_application_wrapper::getSceneAppID() );
    QString appName;
    if ( !appId.isEmpty() && vr::VRApplications() )
    {
        char name[vr::k_unMaxApplicationKeyLength];
        vr::EVRApplicationError error = vr::VRApplicationError_None;
        vr::VRApplications()->GetApplicationPropertyString(
            appId.toUtf8().constData(),
            vr::VRApplicationProperty_Name_String,
            name,
            sizeof( name ),
            &error );
        appName = error == vr::VRApplicationError_None
                      ? QString::fromUtf8( name )
                      : appId;
    }
    m_sceneApp = appName;
    emit statsUpdated();
}

void PerformanceTabController::refreshDisplayInfo()
{
    m_displayTimer.restart();
    auto* system = vr::VRSystem();
    if ( !system )
    {
        return;
    }
    const auto hmd = vr::k_unTrackedDeviceIndex_Hmd;
    vr::ETrackedPropertyError error = vr::TrackedProp_Success;

    const float hz = system->GetFloatTrackedDeviceProperty(
        hmd, vr::Prop_DisplayFrequency_Float, &error );
    m_refreshRate = error == vr::TrackedProp_Success && std::isfinite( hz )
                        ? static_cast<double>( hz )
                        : 0.0;

    std::array<float, 32> rates{};
    const auto bytes = system->GetArrayTrackedDeviceProperty(
        hmd,
        vr::Prop_DisplayAvailableFrameRates_Float_Array,
        vr::k_unFloatPropertyTag,
        rates.data(),
        static_cast<uint32_t>( rates.size() * sizeof( float ) ),
        &error );
    QVariantList available;
    if ( error == vr::TrackedProp_Success )
    {
        const auto count = std::min<std::size_t>( bytes / sizeof( float ),
                                                  rates.size() );
        for ( std::size_t i = 0; i < count; ++i )
        {
            // Sanity check, drivers occasionally report garbage entries.
            if ( std::isfinite( rates[i] ) && rates[i] >= 20.0f
                 && rates[i] <= 500.0f )
            {
                available.push_back( static_cast<double>( rates[i] ) );
            }
        }
        std::sort( available.begin(),
                   available.end(),
                   []( const QVariant& a, const QVariant& b )
                   { return a.toDouble() < b.toDouble(); } );
    }
    m_availableRates = available;

    const auto preferred = ovr_settings_wrapper::getFloat(
        vr::k_pch_SteamVR_Section, vr::k_pch_SteamVR_PreferredRefreshRate );
    m_preferredRate
        = preferred.first == ovr_settings_wrapper::SettingsError::NoError
              ? static_cast<double>( preferred.second )
              : 0.0;

    uint32_t width = 0;
    uint32_t height = 0;
    system->GetRecommendedRenderTargetSize( &width, &height );
    m_renderWidth = static_cast<int>( width );
    m_renderHeight = static_cast<int>( height );

    m_hmdModel = readTrackedString( hmd, vr::Prop_ModelNumber_String );
    m_hmdManufacturer
        = readTrackedString( hmd, vr::Prop_ManufacturerName_String );

    if ( vr::VRCompositor() )
    {
        m_motionSmoothingSupported
            = vr::VRCompositor()->IsMotionSmoothingSupported();
        m_motionSmoothingActive
            = vr::VRCompositor()->IsMotionSmoothingEnabled();
    }
    emit displayChanged();
}

void PerformanceTabController::updatePresetState()
{
    if ( !m_parent )
    {
        return;
    }
    auto& video = m_parent->m_videoTabController;
    QString active;
    if ( !video.allowSupersampleOverride() )
    {
        active = QStringLiteral( "auto" );
    }
    else
    {
        for ( const auto& p : k_presets )
        {
            if ( std::abs( video.superSampling() - p.superSampling ) < 0.01f
                 && video.motionSmoothing() == p.motionSmoothing )
            {
                active = QLatin1String( p.id );
                break;
            }
        }
    }
    if ( active != m_activePreset )
    {
        m_activePreset = active;
        emit presetChanged();
    }
}

bool PerformanceTabController::applyPreset( QString id )
{
    if ( !m_parent )
    {
        return false;
    }
    auto& video = m_parent->m_videoTabController;
    if ( id == QLatin1String( "auto" ) )
    {
        video.setAllowSupersampleOverride( false );
        video.setMotionSmoothing( true );
        qInfo() << "Performance preset applied: auto";
    }
    else
    {
        const auto* preset = findPreset( id );
        if ( !preset )
        {
            qWarning() << "Unknown performance preset" << id;
            return false;
        }
        video.setAllowSupersampleOverride( preset->manualOverride );
        video.setSuperSampling( preset->superSampling );
        video.setMotionSmoothing( preset->motionSmoothing );
        video.setAllowSupersampleFiltering( preset->supersampleFiltering );
        qInfo() << "Performance preset applied:" << id;
    }
    updatePresetState();
    // SteamVR recomputes the recommended size a moment later.
    refreshDisplayInfo();
    return true;
}

bool PerformanceTabController::setPreferredRefreshRate( double hz )
{
    bool listed = false;
    for ( const auto& v : std::as_const( m_availableRates ) )
    {
        if ( std::abs( v.toDouble() - hz ) < 0.5 )
        {
            listed = true;
            break;
        }
    }
    if ( !listed )
    {
        qWarning() << "Refusing refresh rate not offered by the headset:"
                   << hz;
        emit notify( tr( "%1 Hz is not offered by this headset." ).arg( hz ),
                     2 );
        return false;
    }
    const auto error = ovr_settings_wrapper::setFloat(
        vr::k_pch_SteamVR_Section,
        vr::k_pch_SteamVR_PreferredRefreshRate,
        static_cast<float>( hz ) );
    if ( error != ovr_settings_wrapper::SettingsError::NoError )
    {
        emit notify( tr( "SteamVR refused the refresh rate change." ), 2 );
        return false;
    }
    qInfo() << "Preferred refresh rate set to" << hz;
    m_preferredRate = hz;
    emit displayChanged();
    return true;
}

void PerformanceTabController::resetSessionCounters()
{
    m_sessionDroppedOffset = m_lastStats.m_nNumDroppedFrames;
    m_sessionReprojectedOffset = m_lastStats.m_nNumReprojectedFrames;
    m_gpuHistory.clear();
    m_cpuHistory.clear();
    emit statsUpdated();
}

// --------------------------------------------------------------- getters

bool PerformanceTabController::statsAvailable() const
{
    return m_window.valid && m_window.appFps > 0.5;
}
double PerformanceTabController::appFps() const
{
    return m_window.appFps;
}
double PerformanceTabController::compositorFps() const
{
    return m_window.compositorFps;
}
double PerformanceTabController::appCpuMs() const
{
    return m_window.appCpuMs;
}
double PerformanceTabController::appGpuMs() const
{
    return m_window.appGpuMs;
}
double PerformanceTabController::compositorCpuMs() const
{
    return m_window.compositorCpuMs;
}
double PerformanceTabController::compositorGpuMs() const
{
    return m_window.compositorGpuMs;
}
double PerformanceTabController::frameBudgetMs() const
{
    return m_refreshRate > 1.0 ? 1000.0 / m_refreshRate : 0.0;
}
double PerformanceTabController::reprojectionRatio() const
{
    return m_window.reprojectionRatio;
}
int PerformanceTabController::droppedFramesRecent() const
{
    return static_cast<int>( m_window.droppedFrames );
}
int PerformanceTabController::droppedFramesSession() const
{
    return static_cast<int>( m_lastStats.m_nNumDroppedFrames
                             - std::min( m_lastStats.m_nNumDroppedFrames,
                                         m_sessionDroppedOffset ) );
}
int PerformanceTabController::reprojectedFramesSession() const
{
    return static_cast<int>( m_lastStats.m_nNumReprojectedFrames
                             - std::min( m_lastStats.m_nNumReprojectedFrames,
                                         m_sessionReprojectedOffset ) );
}
QVariantList PerformanceTabController::gpuHistory() const
{
    QVariantList l;
    l.reserve( static_cast<qsizetype>( m_gpuHistory.size() ) );
    for ( auto v : m_gpuHistory )
    {
        l.push_back( v );
    }
    return l;
}
QVariantList PerformanceTabController::cpuHistory() const
{
    QVariantList l;
    l.reserve( static_cast<qsizetype>( m_cpuHistory.size() ) );
    for ( auto v : m_cpuHistory )
    {
        l.push_back( v );
    }
    return l;
}
QString PerformanceTabController::sceneApplication() const
{
    return m_sceneApp;
}
int PerformanceTabController::performanceState() const
{
    return classifyPerformance( m_window.appGpuMs,
                                m_window.appCpuMs,
                                frameBudgetMs(),
                                m_window.reprojectionRatio,
                                statsAvailable() );
}
double PerformanceTabController::refreshRate() const
{
    return m_refreshRate;
}
QVariantList PerformanceTabController::availableRefreshRates() const
{
    return m_availableRates;
}
bool PerformanceTabController::refreshRateSelectable() const
{
    return m_availableRates.size() > 1;
}
double PerformanceTabController::preferredRefreshRate() const
{
    return m_preferredRate;
}
int PerformanceTabController::renderWidth() const
{
    return m_renderWidth;
}
int PerformanceTabController::renderHeight() const
{
    return m_renderHeight;
}
QString PerformanceTabController::hmdModel() const
{
    return m_hmdModel;
}
QString PerformanceTabController::hmdManufacturer() const
{
    return m_hmdManufacturer;
}
bool PerformanceTabController::motionSmoothingSupported() const
{
    return m_motionSmoothingSupported;
}
bool PerformanceTabController::motionSmoothingActive() const
{
    return m_motionSmoothingActive;
}
QString PerformanceTabController::gpuName() const
{
    return m_gpuName;
}
QString PerformanceTabController::activePreset() const
{
    return m_activePreset;
}

QString PerformanceTabController::recommendedPreset() const
{
    switch ( performanceState() )
    {
    case 3:
        return QStringLiteral( "performance" );
    case 2:
        return QStringLiteral( "balanced" );
    case 1:
    {
        const double worst = std::max( m_window.appGpuMs, m_window.appCpuMs );
        // Comfortable GPU headroom: a higher render resolution fits.
        if ( frameBudgetMs() > 0.0 && worst < frameBudgetMs() * 0.55
             && m_window.reprojectionRatio < 0.01 )
        {
            return QStringLiteral( "quality" );
        }
        return QStringLiteral( "balanced" );
    }
    default:
        return {};
    }
}

QString PerformanceTabController::recommendation() const
{
    const double budget = frameBudgetMs();
    switch ( performanceState() )
    {
    case 3:
        if ( m_window.appCpuMs > m_window.appGpuMs )
        {
            return tr( "The application is CPU bound (%1 ms for a %2 ms "
                       "budget). Lowering resolution won't help much, reduce "
                       "in-game CPU settings or the refresh rate." )
                .arg( m_window.appCpuMs, 0, 'f', 1 )
                .arg( budget, 0, 'f', 1 );
        }
        return tr( "The GPU misses its frame budget (%1 ms for %2 ms). Use "
                   "the Performance preset or a lower refresh rate." )
            .arg( m_window.appGpuMs, 0, 'f', 1 )
            .arg( budget, 0, 'f', 1 );
    case 2:
        return tr( "Frame timing is close to the limit. Balanced keeps "
                   "reprojection rare." );
    case 1:
        if ( recommendedPreset() == QLatin1String( "quality" ) )
        {
            return tr( "Plenty of GPU headroom (%1 ms used of %2 ms). Visual "
                       "Quality should stay smooth." )
                .arg( m_window.appGpuMs, 0, 'f', 1 )
                .arg( budget, 0, 'f', 1 );
        }
        return tr( "Frame timing is healthy for this application." );
    default:
        return tr( "Start a VR application to get advice based on its "
                   "measured frame timing." );
    }
}

} // namespace advsettings
