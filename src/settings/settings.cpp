#include <utility>
#include <QtLogging>
#include <QtDebug>
#include "../overlaycontroller.h"
#include "internal/settings_controller.h"

namespace settings
{
bool applyPendingOperations();

namespace
{
    // Constructed on first use rather than during static initialization, so
    // that staged maintenance (backup restore, category reset, recovery of a
    // corrupted file) is applied before any value is read.
    SettingsController& controller()
    {
        [[maybe_unused]] static const bool pendingApplied
            = applyPendingOperations();
        static SettingsController instance{};
        return instance;
    }
} // namespace

void saveChangedSettings()
{
    controller().saveChangedSettings();
}

void saveAllSettings()
{
    qInfo() << "Saving all settings.";
    controller().saveAllSettings();
    qInfo() << "All settings saved.";
}

[[nodiscard]] bool getSetting( const BoolSetting setting )
{
    return controller().getSetting<bool>( setting );
}

void setSetting( const BoolSetting setting, const bool value )
{
    controller().setSetting( setting, value );
}

[[nodiscard]] double getSetting( const DoubleSetting setting )
{
    return controller().getSetting<double>( setting );
}

void setSetting( const DoubleSetting setting, const double value )
{
    controller().setSetting( setting, value );
}

[[nodiscard]] int getSetting( const IntSetting setting )
{
    return controller().getSetting<int>( setting );
}

void setSetting( const IntSetting setting, const int value )
{
    controller().setSetting( setting, value );
}

[[nodiscard]] std::string getSetting( const StringSetting setting )
{
    return controller().getSetting<std::string>( setting );
}

void setSetting( const StringSetting setting, const std::string value )
{
    controller().setSetting( setting, value );
}

std::string initializeAndGetSettingsPath()
{
    // The static object is initialized the first time the function is called.
    // Having a dedicated function for this allows more control over when this
    // happens.
    return controller().getSettingsFileName();
}

std::string getSettingsAndValues()
{
    return controller().getSettingsAndValues();
}

} // namespace settings
