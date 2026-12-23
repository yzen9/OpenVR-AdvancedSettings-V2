
#pragma once

#include <QObject>
#include <QDebug>
#include <atomic>
#include <map>
#include <memory>
#include <chrono>
#include <thread>
#include <openvr.h>
#include <cmath>
#include "../utils/FrameRateUtils.h"
#include "../utils/ChaperoneDimmer.h"
#include "../utils/ChaperoneUtils.h"
#include "../settings/settings_object.h"
#include "ChaperoneProfile.h"
#include "MoveCenterTabController.h"
#include "../openvr/ovr_overlay_wrapper.h"
#include "../openvr/ovr_settings_wrapper.h"
#include <utility>

class QQuickWindow;
// application namespace

namespace advsettings
{
// forward declaration
class OverlayController;

class ChaperoneTabController : public QObject
{
    Q_OBJECT
    Q_PROPERTY( float boundsVisibility READ boundsVisibility WRITE
                    setBoundsVisibility NOTIFY boundsVisibilityChanged )
    Q_PROPERTY( float fadeDistance READ fadeDistance WRITE setFadeDistance
                    NOTIFY fadeDistanceChanged )
    Q_PROPERTY( float height READ height WRITE setHeight NOTIFY heightChanged )
    Q_PROPERTY( bool centerMarker READ centerMarker WRITE setCenterMarker NOTIFY
                    centerMarkerChanged )
    Q_PROPERTY( bool playSpaceMarker READ playSpaceMarker WRITE
                    setPlaySpaceMarker NOTIFY playSpaceMarkerChanged )
    Q_PROPERTY( bool forceBounds READ forceBounds WRITE setForceBounds NOTIFY
                    forceBoundsChanged )
    Q_PROPERTY( bool disableChaperone READ disableChaperone WRITE
                    setDisableChaperone NOTIFY disableChaperoneChanged )

    Q_PROPERTY( bool chaperoneSwitchToBeginnerEnabled READ
                    isChaperoneSwitchToBeginnerEnabled WRITE
                        setChaperoneSwitchToBeginnerEnabled NOTIFY
                            chaperoneSwitchToBeginnerEnabledChanged )
    Q_PROPERTY( float chaperoneSwitchToBeginnerDistance READ
                    chaperoneSwitchToBeginnerDistance WRITE
                        setChaperoneSwitchToBeginnerDistance NOTIFY
                            chaperoneSwitchToBeginnerDistanceChanged )

    Q_PROPERTY( bool chaperoneHapticFeedbackEnabled READ
                    isChaperoneHapticFeedbackEnabled WRITE
                        setChaperoneHapticFeedbackEnabled NOTIFY
                            chaperoneHapticFeedbackEnabledChanged )
    Q_PROPERTY( float chaperoneHapticFeedbackDistance READ
                    chaperoneHapticFeedbackDistance WRITE
                        setChaperoneHapticFeedbackDistance NOTIFY
                            chaperoneHapticFeedbackDistanceChanged )

    Q_PROPERTY(
        bool chaperoneAlarmSoundEnabled READ isChaperoneAlarmSoundEnabled WRITE
            setChaperoneAlarmSoundEnabled NOTIFY
                chaperoneAlarmSoundEnabledChanged )
    Q_PROPERTY(
        bool chaperoneAlarmSoundLooping READ isChaperoneAlarmSoundLooping WRITE
            setChaperoneAlarmSoundLooping NOTIFY
                chaperoneAlarmSoundLoopingChanged )
    Q_PROPERTY( bool chaperoneAlarmSoundAdjustVolume READ
                    isChaperoneAlarmSoundAdjustVolume WRITE
                        setChaperoneAlarmSoundAdjustVolume NOTIFY
                            chaperoneAlarmSoundAdjustVolumeChanged )
    Q_PROPERTY(
        float chaperoneAlarmSoundDistance READ chaperoneAlarmSoundDistance WRITE
            setChaperoneAlarmSoundDistance NOTIFY
                chaperoneAlarmSoundDistanceChanged )

    Q_PROPERTY( float chaperoneDimHeight READ chaperoneDimHeight WRITE
                    setChaperoneDimHeight NOTIFY chaperoneDimHeightChanged )

    Q_PROPERTY(
        bool chaperoneShowDashboardEnabled READ isChaperoneShowDashboardEnabled
            WRITE setChaperoneShowDashboardEnabled NOTIFY
                chaperoneShowDashboardEnabledChanged )
    Q_PROPERTY(
        float chaperoneShowDashboardDistance READ chaperoneShowDashboardDistance
            WRITE setChaperoneShowDashboardDistance NOTIFY
                chaperoneShowDashboardDistanceChanged )
    Q_PROPERTY( int chaperoneColorR READ chaperoneColorR WRITE
                    setChaperoneColorR NOTIFY chaperoneColorRChanged )
    Q_PROPERTY( int chaperoneColorG READ chaperoneColorG WRITE
                    setChaperoneColorG NOTIFY chaperoneColorGChanged )
    Q_PROPERTY( int chaperoneColorB READ chaperoneColorB WRITE
                    setChaperoneColorB NOTIFY chaperoneColorBChanged )
    Q_PROPERTY( int chaperoneColorA READ chaperoneColorA WRITE
                    setChaperoneColorA NOTIFY chaperoneColorAChanged )
    Q_PROPERTY( int collisionBoundStyle READ collisionBoundStyle WRITE
                    setCollisionBoundStyle NOTIFY collisionBoundStyleChanged )
    Q_PROPERTY( bool chaperoneFloorToggle READ chaperoneFloorToggle WRITE
                    setChaperoneFloorToggle NOTIFY chaperoneFloorToggleChanged )
    Q_PROPERTY( bool centerMarkerNew READ centerMarkerNew WRITE
                    setCenterMarkerNew NOTIFY centerMarkerNewChanged )
private:
    OverlayController* parent;

    float m_fadeDistance = 0.7f;
    float m_height = 2.0f;
    bool m_centerMarker = false;
    bool m_playSpaceMarker = false;
    bool m_forceBounds = false;

    bool m_chaperoneSwitchToBeginnerActive = false;
    int32_t m_chaperoneSwitchToBeginnerLastStyle = 0;

    // Read by the haptic feedback thread
    std::atomic<bool> m_chaperoneHapticFeedbackActive = false;
    std::thread m_chaperoneHapticFeedbackThread;

    bool m_chaperoneAlarmSoundActive = false;

    bool m_chaperoneShowDashboardActive = false;

    unsigned settingsUpdateCounter = 0;
    void updateChaperoneSettings();

    bool m_isHapticGood = true;
    bool m_isHMDActive = false;
    bool m_isProxActive = false;
    bool m_HMDHasProx = false;
    bool m_leftHapticClickActivated = false;
    bool m_rightHapticClickActivated = false;

    int m_chaperoneColorR = 0;
    int m_chaperoneColorG = 255;
    int m_chaperoneColorB = 255;
    int m_chaperoneColorA = 153;

    int m_collisionBoundStyle = 0;

    bool m_chaperoneFloorToggle = false;

    bool m_autosaveComplete = false;

    int m_updateTicksChaperoneReload = 0;

    vr::VRActionHandle_t m_rightActionHandle;
    vr::VRActionHandle_t m_leftActionHandle;
    vr::VRInputValueHandle_t m_leftInputHandle;
    vr::VRInputValueHandle_t m_rightInputHandle;

    vr::VROverlayHandle_t m_chaperoneFloorOverlayHandle
        = vr::k_ulOverlayHandleInvalid;

    std::vector<ChaperoneProfile> chaperoneProfiles;

    std::map<int, std::unique_ptr<QImage>> m_floorMarkers;
    void initCenterMarkerOverlay();
    void updateCenterMarkerOverlayColor();
    void checkCenterMarkerOverlayRotationCount();
    int m_rotationUpdateCounter = 0;
    int m_rotationCurrent = 0;
    bool m_centerMarkerOverlayIsInit = false;

    utils::ChaperoneDimmer m_dimmer;
    void writeFadeDistance( float value );

    vr::ETrackingUniverseOrigin m_trackingUniverse
        = vr::TrackingUniverseRawAndUncalibrated;

public:
    ~ChaperoneTabController();

    void initStage1();
    void initStage2( OverlayController* parent );

    void eventLoopTick( vr::ETrackingUniverseOrigin universe,
                        vr::TrackedDevicePose_t* devicePoses );
    void dashboardLoopTick();
    void handleChaperoneWarnings( float distance );

    void updateCenterMarkerOverlay( vr::HmdMatrix34_t* centerPlaySpaceMatrix );

    float fadeDistance();
    float height();
    bool centerMarker();
    bool playSpaceMarker();
    bool forceBounds() const;
    bool disableChaperone() const;

    int chaperoneColorR();
    int chaperoneColorG();
    int chaperoneColorB();
    int chaperoneColorA();
    float boundsVisibility();
    int getChaperoneProfileIndex();

    bool centerMarkerNew();
    bool m_centerMarkerOverlayNeedsUpdate = false;

    bool chaperoneFloorToggle();

    int collisionBoundStyle();

    float chaperoneDimHeight() const;

    void setRightHapticActionHandle( vr::VRActionHandle_t handle );
    void setLeftHapticActionHandle( vr::VRActionHandle_t handle );
    void setRightInputHandle( vr::VRInputValueHandle_t handle );
    void setLeftInputHandle( vr::VRInputValueHandle_t handle );

    void setProxState( bool value );

    bool isChaperoneSwitchToBeginnerEnabled() const;
    float chaperoneSwitchToBeginnerDistance() const;

    bool isChaperoneHapticFeedbackEnabled() const;
    float chaperoneHapticFeedbackDistance() const;

    bool isChaperoneAlarmSoundEnabled() const;
    bool isChaperoneAlarmSoundLooping() const;
    bool isChaperoneAlarmSoundAdjustVolume() const;
    float chaperoneAlarmSoundDistance() const;

    bool isChaperoneShowDashboardEnabled() const;
    float chaperoneShowDashboardDistance() const;

    void reloadChaperoneProfiles();
    void saveChaperoneProfiles();

    Q_INVOKABLE unsigned getChaperoneProfileCount();
    Q_INVOKABLE QString getChaperoneProfileName( unsigned index );

    std::pair<bool, unsigned>
        getChaperoneProfileIndexFromName( std::string name );
    void createNewAutosaveProfile();

    // actions
    void addLeftHapticClick( bool leftHapticClickPressed );
    void addRightHapticClick( bool rightHapticClickPressed );

public slots:
    void setBoundsVisibility( float value, bool notify = true );
    void setFadeDistance( float value, bool notify = true );
    void setHeight( float value, bool notify = true );
    void updateHeight( float value, bool notify = true );
    void setCenterMarker( bool value, bool notify = true );
    void setPlaySpaceMarker( bool value, bool notify = true );
    void setForceBounds( bool value, bool notify = true );
    void setDisableChaperone( bool value, bool notify = true );

    void setChaperoneSwitchToBeginnerEnabled( bool value, bool notify = true );
    void setChaperoneSwitchToBeginnerDistance( float value,
                                               bool notify = true );

    void setChaperoneHapticFeedbackEnabled( bool value, bool notify = true );
    void setChaperoneHapticFeedbackDistance( float value, bool notify = true );

    void setChaperoneAlarmSoundEnabled( bool value, bool notify = true );
    void setChaperoneAlarmSoundLooping( bool value, bool notify = true );
    void setChaperoneAlarmSoundAdjustVolume( bool value, bool notify = true );
    void setChaperoneAlarmSoundDistance( float value, bool notify = true );

    void setChaperoneShowDashboardEnabled( bool value, bool notify = true );
    void setChaperoneShowDashboardDistance( float value, bool notify = true );

    void setChaperoneDimHeight( float value, bool notify = true );

    void setChaperoneColorR( int value, bool notify = true );
    void setChaperoneColorG( int value, bool notify = true );
    void setChaperoneColorB( int value, bool notify = true );
    void setChaperoneColorA( int value, bool notify = true );

    void setCenterMarkerNew( bool value, bool notify = true );

    void setCollisionBoundStyle( int value,
                                 bool notify = true,
                                 bool isTemp = false );
    void setChaperoneFloorToggle( bool value, bool notify = true );

    void flipOrientation( double degrees = 180 );
    void reloadFromDisk();

    void addChaperoneProfile( QString name,
                              bool includeGeometry,
                              bool includeVisbility,
                              bool includeFadeDistance,
                              bool includeCenterMarker,
                              bool includePlaySpaceMarker,
                              bool includeFloorBounds,
                              bool includeBoundsColor,
                              bool includeChaperoneStyle,
                              bool includeForceBounds,
                              bool includesProximityWarningSettings );
    void applyChaperoneProfile( unsigned index );
    void deleteChaperoneProfile( unsigned index );
    void applyAutosavedProfile();

    void reset();

    void shutdown();

signals:
    // Shown as a toast. Severity: 0 info, 1 success, 2 warning, 3 error.
    void notify( QString message, int severity );
    void boundsVisibilityChanged( float value );
    void fadeDistanceChanged( float value );
    void heightChanged( float value );
    void chaperoneDimHeightChanged( float value );
    void centerMarkerChanged( bool value );
    void playSpaceMarkerChanged( bool value );
    void forceBoundsChanged( bool value );
    void disableChaperoneChanged( bool value );

    void chaperoneSwitchToBeginnerEnabledChanged( bool value );
    void chaperoneSwitchToBeginnerDistanceChanged( float value );

    void chaperoneHapticFeedbackEnabledChanged( bool value );
    void chaperoneHapticFeedbackDistanceChanged( float value );

    void chaperoneAlarmSoundEnabledChanged( bool value );
    void chaperoneAlarmSoundLoopingChanged( bool value );
    void chaperoneAlarmSoundAdjustVolumeChanged( bool value );
    void chaperoneAlarmSoundDistanceChanged( float value );

    void chaperoneShowDashboardEnabledChanged( bool value );
    void chaperoneShowDashboardDistanceChanged( float value );

    void chaperoneColorRChanged( int value );
    void chaperoneColorGChanged( int value );
    void chaperoneColorBChanged( int value );
    void chaperoneColorAChanged( int value );

    void collisionBoundStyleChanged( int value );

    void chaperoneFloorToggleChanged( bool value );
    void centerMarkerNewChanged( bool value );

    void chaperoneProfilesUpdated();
};

} // namespace advsettings
