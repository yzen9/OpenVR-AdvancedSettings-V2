#pragma once
#include <QJsonObject>
#include <QJsonValue>
#include <QString>

// Per-program NVIDIA driver settings, through the DRS functions of NVAPI.
// nvapi64.dll comes with the driver and is loaded on demand, so the
// application starts the same on PCs without an NVIDIA card.
// Only the profile that holds vrchat.exe is ever touched.
namespace vrchat_performance::nvidia
{
bool available();
// true: vrchat.exe has a profile, "profile-only": a "VRChat" profile exists
// without the program in it, null: neither. Undefined on error.
QJsonValue readProfile( QString* error );
bool writeProfile( const QJsonValue& value, QString* error );
// Value stored in the profile of vrchat.exe, null when it isn't there.
QJsonValue readSetting( const QString& id, QString* error );
bool writeSetting( const QString& id, const QJsonValue& value, QString* error );
// Name and relevant values of the profile, for the backup.
QJsonObject exportProfile();
} // namespace vrchat_performance::nvidia
