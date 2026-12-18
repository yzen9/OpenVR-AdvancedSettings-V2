#pragma once

#include <QElapsedTimer>
#include <QObject>
#include <QVariantList>
#include <openvr.h>
#include <deque>

// application namespace
namespace advsettings
{
// forward declaration
class OverlayController;

// Pure frame statistics computed from two Compositor_CumulativeStats samples.
// Kept free of OpenVR calls so it can be unit tested.
struct FrameStatsWindow
{
    bool valid = false;
    double appFps = 0.0;
    double compositorFps = 0.0;
    double appCpuMs = 0.0;
    double appGpuMs = 0.0;
    double compositorCpuMs = 0.0;
    double compositorGpuMs = 0.0;
    double reprojectionRatio = 0.0;
    unsigned droppedFrames = 0;
    unsigned reprojectedFrames = 0;
};

FrameStatsWindow computeFrameStats( const vr::Compositor_CumulativeStats& prev,
                                    const vr::Compositor_CumulativeStats& cur,
                                    double elapsedSeconds );

// Performance presets. Only settings SteamVR really exposes are touched.
struct PerformancePreset
{
    const char* id;
    bool manualOverride;
    float superSampling;
    bool motionSmoothing;
    bool supersampleFiltering;
};

// Live VR performance data (frame timing, resolution, refresh rate) and the
// controls that act on SteamVR's real rendering settings.
class PerformanceTabController : public QObject
{
    Q_OBJECT

    // Live statistics (updated a few times per second while visible).
    Q_PROPERTY( bool statsAvailable READ statsAvailable NOTIFY statsUpdated )
    Q_PROPERTY( double appFps READ appFps NOTIFY statsUpdated )
    Q_PROPERTY( double compositorFps READ compositorFps NOTIFY statsUpdated )
    Q_PROPERTY( double appCpuMs READ appCpuMs NOTIFY statsUpdated )
    Q_PROPERTY( double appGpuMs READ appGpuMs NOTIFY statsUpdated )
    Q_PROPERTY( double compositorCpuMs READ compositorCpuMs NOTIFY
                    statsUpdated )
    Q_PROPERTY( double compositorGpuMs READ compositorGpuMs NOTIFY
                    statsUpdated )
    Q_PROPERTY( double frameBudgetMs READ frameBudgetMs NOTIFY statsUpdated )
    Q_PROPERTY( double reprojectionRatio READ reprojectionRatio NOTIFY
                    statsUpdated )
    Q_PROPERTY( int droppedFramesRecent READ droppedFramesRecent NOTIFY
                    statsUpdated )
    Q_PROPERTY( int droppedFramesSession READ droppedFramesSession NOTIFY
                    statsUpdated )
    Q_PROPERTY( int reprojectedFramesSession READ reprojectedFramesSession
                    NOTIFY statsUpdated )
    Q_PROPERTY( QVariantList gpuHistory READ gpuHistory NOTIFY statsUpdated )
    Q_PROPERTY( QVariantList cpuHistory READ cpuHistory NOTIFY statsUpdated )
    Q_PROPERTY( QString sceneApplication READ sceneApplication NOTIFY
                    statsUpdated )
    // 0 = idle, 1 = good, 2 = tight, 3 = over budget
    Q_PROPERTY( int performanceState READ performanceState NOTIFY
                    statsUpdated )

    // Display / HMD
    Q_PROPERTY( double refreshRate READ refreshRate NOTIFY displayChanged )
    Q_PROPERTY( QVariantList availableRefreshRates READ availableRefreshRates
                    NOTIFY displayChanged )
    Q_PROPERTY( bool refreshRateSelectable READ refreshRateSelectable NOTIFY
                    displayChanged )
    Q_PROPERTY( double preferredRefreshRate READ preferredRefreshRate NOTIFY
                    displayChanged )
    Q_PROPERTY( int renderWidth READ renderWidth NOTIFY displayChanged )
    Q_PROPERTY( int renderHeight READ renderHeight NOTIFY displayChanged )
    Q_PROPERTY( QString hmdModel READ hmdModel NOTIFY displayChanged )
    Q_PROPERTY( QString hmdManufacturer READ hmdManufacturer NOTIFY
                    displayChanged )
    Q_PROPERTY( bool motionSmoothingSupported READ motionSmoothingSupported
                    NOTIFY displayChanged )
    Q_PROPERTY( bool motionSmoothingActive READ motionSmoothingActive NOTIFY
                    displayChanged )
    Q_PROPERTY( QString gpuName READ gpuName NOTIFY displayChanged )

    // Presets and advice
    Q_PROPERTY( QString activePreset READ activePreset NOTIFY presetChanged )
    Q_PROPERTY( QString recommendation READ recommendation NOTIFY
                    statsUpdated )
    Q_PROPERTY( QString recommendedPreset READ recommendedPreset NOTIFY
                    statsUpdated )

public:
    static constexpr double k_minSuperSampling = 0.2;
    static constexpr double k_maxSuperSampling = 5.0;
    static constexpr int k_historyLength = 90;

    void initStage2( OverlayController* parent );
    void dashboardLoopTick();
    // Device or compositor events that may change the display mode.
    void handleDisplayEvent();
    void setGpuName( const QString& name );

    bool statsAvailable() const;
    double appFps() const;
    double compositorFps() const;
    double appCpuMs() const;
    double appGpuMs() const;
    double compositorCpuMs() const;
    double compositorGpuMs() const;
    double frameBudgetMs() const;
    double reprojectionRatio() const;
    int droppedFramesRecent() const;
    int droppedFramesSession() const;
    int reprojectedFramesSession() const;
    QVariantList gpuHistory() const;
    QVariantList cpuHistory() const;
    QString sceneApplication() const;
    int performanceState() const;

    double refreshRate() const;
    QVariantList availableRefreshRates() const;
    bool refreshRateSelectable() const;
    double preferredRefreshRate() const;
    int renderWidth() const;
    int renderHeight() const;
    QString hmdModel() const;
    QString hmdManufacturer() const;
    bool motionSmoothingSupported() const;
    bool motionSmoothingActive() const;
    QString gpuName() const;

    QString activePreset() const;
    QString recommendation() const;
    QString recommendedPreset() const;

    static const PerformancePreset* findPreset( const QString& id );
    // 0 idle, 1 good, 2 tight, 3 over budget. Exposed for tests.
    static int classifyPerformance( double gpuMs,
                                    double cpuMs,
                                    double budgetMs,
                                    double reprojection,
                                    bool hasApp );

public slots:
    // Applies one of "performance", "balanced", "quality" or "auto".
    bool applyPreset( QString id );
    // Requests a refresh rate from SteamVR. Returns false if the headset
    // doesn't list it as available.
    bool setPreferredRefreshRate( double hz );
    void resetSessionCounters();
    void refreshDisplayInfo();

signals:
    void statsUpdated();
    void displayChanged();
    void presetChanged();
    void notify( QString message, int severity );

private:
    void sampleStats();
    void updatePresetState();

    OverlayController* m_parent = nullptr;
    QElapsedTimer m_sampleTimer;
    QElapsedTimer m_displayTimer;
    vr::Compositor_CumulativeStats m_lastStats{};
    bool m_haveLastStats = false;
    FrameStatsWindow m_window;
    unsigned m_sessionDroppedOffset = 0;
    unsigned m_sessionReprojectedOffset = 0;
    std::deque<double> m_gpuHistory;
    std::deque<double> m_cpuHistory;
    QString m_sceneApp;

    double m_refreshRate = 0.0;
    QVariantList m_availableRates;
    double m_preferredRate = 0.0;
    int m_renderWidth = 0;
    int m_renderHeight = 0;
    QString m_hmdModel;
    QString m_hmdManufacturer;
    bool m_motionSmoothingSupported = false;
    bool m_motionSmoothingActive = false;
    QString m_gpuName;
    QString m_activePreset;
};

} // namespace advsettings
