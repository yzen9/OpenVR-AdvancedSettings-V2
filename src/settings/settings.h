#pragma once
#include <string>
#include <vector>
#include <cstddef>

namespace settings
{
enum class BoolSetting
{
    PLAYSPACE_lockXToggle,
    PLAYSPACE_lockYToggle,
    PLAYSPACE_lockZToggle,
    PLAYSPACE_lockRollToggle,
    PLAYSPACE_lockPitchToggle,
    PLAYSPACE_lockYawToggle,
    PLAYSPACE_momentumSave,
    PLAYSPACE_turnBindLeft,
    PLAYSPACE_turnBindRight,
    PLAYSPACE_turnBounds,
    PLAYSPACE_moveShortcutLeft,
    PLAYSPACE_moveShortcutRight,
    PLAYSPACE_dragBounds,
    PLAYSPACE_universeCenteredRotation,
    PLAYSPACE_showLogMatricesButton,
    PLAYSPACE_orientShortcutLeft,
    PLAYSPACE_orientShortcutRight,
    PLAYSPACE_orientShortcutCustom,
    PLAYSPACE_moveShortcutCustom,
    PLAYSPACE_frameDashboardFix,
    PLAYSPACE_frameFloorPanelForced,
    PLAYSPACE_invertSpaceOrient,

    APPLICATION_disableVersionCheck,
    APPLICATION_previousShutdownSafe,
    APPLICATION_vsyncDisabled,
    APPLICATION_enableDebug,
    APPLICATION_enableExclusiveInput,
    APPLICATION_crashRecoveryDisabled2,
    APPLICATION_autoApplyChaperone,
    APPLICATION_desktopModeToggle,
    APPLICATION_hideSocials,

    AUDIO_pttEnabled,
    AUDIO_pttShowNotification,
    AUDIO_micProximitySensorCanMute,
    AUDIO_micReversePtt,

    UTILITY_alarmEnabled,
    UTILITY_vrcDebug,
    UTILITY_trackerOverlayEnabled,

    VIDEO_brightnessEnabled,
    VIDEO_isOverlayMethodActive,
    VIDEO_colorOverlayEnabled,

    CHAPERONE_chaperoneSwitchToBeginnerEnabled,
    CHAPERONE_chaperoneHapticFeedbackEnabled,
    CHAPERONE_chaperoneAlarmSoundEnabled,
    CHAPERONE_chaperoneAlarmSoundLooping,
    CHAPERONE_chaperoneAlarmSoundAdjustVolume,
    CHAPERONE_chaperoneShowDashboardEnabled,
    CHAPERONE_disableChaperone,
    CHAPERONE_centerMarkerNew,

    ROTATION_autoturnEnabled,
    ROTATION_autoturnUseCornerAngle,
    ROTATION_autoturnVestibularMotionEnabled,
    ROTATION_autoturnViewRatchettingEnabled,
    ROTATION_autoturnShowNotification,
    // LAST_ENUMERATOR must always be set to the last value
    STEAMVR_perappBindEnabled,

    // V2 interface and application settings
    INTERFACE_animationsEnabled,
    INTERFACE_notificationsEnabled,
    APPLICATION_safeModeNextStart,
    APPLICATION_autoBackupEnabled,
    LAST_ENUMERATOR = APPLICATION_autoBackupEnabled,
};

enum class DoubleSetting
{
    PLAYSPACE_heightToggleOffset,
    PLAYSPACE_gravityStrength,
    PLAYSPACE_flingStrength,
    PLAYSPACE_dragMult,

    APPLICATION_appVolume,

    VIDEO_brightnessOpacityValue,
    VIDEO_colorOverlayOpacity,
    VIDEO_colorRed,
    VIDEO_colorGreen,
    VIDEO_colorBlue,

    CHAPERONE_switchToBeginnerDistance,
    CHAPERONE_hapticFeedbackDistance,
    CHAPERONE_alarmSoundDistance,
    CHAPERONE_showDashboardDistance,
    CHAPERONE_fadeDistanceRemembered,
    CHAPERONE_dimHeight,

    ROTATION_activationDistance,
    ROTATION_deactivateDistance,
    ROTATION_cordDetanglingAngle,
    ROTATION_autoturnMinCordTangle,
    ROTATION_autoturnVestibularMotionRadius,
    ROTATION_autoturnViewRatchettingPercent,

    INTERFACE_cornerRadius,
    INTERFACE_textScale,
    INTERFACE_elementScale,
    INTERFACE_overlayWidth,
    INTERFACE_overlayAlpha,
    // LAST_ENUMERATOR must always be set to the last value
    LAST_ENUMERATOR = INTERFACE_overlayAlpha,
};

enum class StringSetting
{
    KEYBOARDSHORTCUT_keyboardOne,
    KEYBOARDSHORTCUT_keyboardTwo,
    KEYBOARDSHORTCUT_keyboardThree,
    KEYBOARDSHORTCUT_keyPressMisc,
    KEYBOARDSHORTCUT_keyPressSystem,

    APPLICATION_autoApplyChaperoneName,
    APPLICATION_language,

    PLAYSPACE_customOrientDevice,
    PLAYSPACE_leftOrientDevice,
    PLAYSPACE_rightOrientDevice,
    PLAYSPACE_leftDragDevice,
    PLAYSPACE_rightDragDevice,
    PLAYSPACE_customDragDevice,

    INTERFACE_accentColor,
    PROFILES_activeProfile,

    // LAST_ENUMERATOR must always be set to the last value
    LAST_ENUMERATOR = PROFILES_activeProfile,
};

enum class IntSetting
{
    PLAYSPACE_snapTurnAngle,
    PLAYSPACE_smoothTurnRate,
    PLAYSPACE_dragComfortFactor,
    PLAYSPACE_turnComfortFactor,
    PLAYSPACE_frictionPercent,

    APPLICATION_customTickRateMs,

    UTILITY_alarmHour,
    UTILITY_alarmMinute,
    UTILITY_alarmSecond,

    ROTATION_autoturnLinearTurnSpeed,
    // LAST_ENUMERATOR must always be set to the last value
    ROTATION_autoturnMode,

    INTERFACE_themeMode,
    INTERFACE_surfaceTint,
    INTERFACE_cardStyle,
    INTERFACE_density,
    INTERFACE_indicatorStyle,
    LAST_ENUMERATOR = INTERFACE_indicatorStyle,
};

std::string initializeAndGetSettingsPath();

std::string getSettingsAndValues();

void saveChangedSettings();

void saveAllSettings();

[[nodiscard]] bool getSetting( const BoolSetting setting );
void setSetting( const BoolSetting setting, const bool value );

[[nodiscard]] double getSetting( const DoubleSetting setting );
void setSetting( const DoubleSetting setting, const double value );

[[nodiscard]] int getSetting( const IntSetting setting );
void setSetting( const IntSetting setting, const int value );

[[nodiscard]] std::string getSetting( const StringSetting setting );
void setSetting( const StringSetting setting, const std::string value );

// ---------------------------------------------------------------------------
// V2 settings maintenance (settings_maintenance.cpp)
//
// Backups are full copies of the settings file in a "backups" folder next to
// it. Restores and category resets are staged and applied at the next start,
// before any setting is read, so the running app can never overwrite them.
// ---------------------------------------------------------------------------
struct BackupInfo
{
    std::string fileName;
    std::string fullPath;
    long long sizeBytes = 0;
    long long modifiedMsecsSinceEpoch = 0;
};

[[nodiscard]] std::string backupDirectory();
// Writes the current settings to disk, then copies them into the backup
// folder. Returns the new backup's file name, or an empty string on failure.
std::string createBackup( const std::string& reason );
[[nodiscard]] std::vector<BackupInfo> listBackups();
bool deleteBackup( const std::string& fileName );
// Keeps the newest maxCount automatic backups.
void pruneBackups( std::size_t maxCount );
// Creates an automatic backup when the newest one is older than maxAgeHours.
void autoBackupIfDue( int maxAgeHours, std::size_t maxCount );

bool stageRestore( const std::string& backupFileName );
bool stageCategoryReset( const std::string& qtGroupName );
void cancelPendingOperations();
[[nodiscard]] bool hasPendingOperations();
[[nodiscard]] std::string pendingOperationsSummary();
// Set when the previous settings file was unreadable and a backup was used.
[[nodiscard]] bool recoveredFromCorruption();
// Path of the copy made of an unreadable settings file that had no backup to
// recover from. Empty when nothing was lost.
[[nodiscard]] std::string unreadableSettingsCopy();
// The QSettings groups that a category reset may target.
[[nodiscard]] std::vector<std::string> resettableGroups();

} // namespace settings
