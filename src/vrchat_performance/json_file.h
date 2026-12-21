#pragma once
#include "perf_types.h"
#include <QByteArray>
#include <QJsonObject>
#include <QJsonValue>
#include <QString>
#include <QStringList>

// Careful edits of JSON files owned by other programs: only the requested key
// changes, everything else is kept, and a file that isn't valid JSON is never
// touched.
namespace vrchat_performance
{
// Reads the object in a file. A missing file gives an empty object and
// *exists = false. Returns false when the file is unreadable or invalid.
bool readJsonFile( const QString& path,
                   QJsonObject* out,
                   bool* exists,
                   QString* error );
// Replaces the file in one step, then reads it back.
bool writeJsonFile( const QString& path,
                    const QJsonObject& object,
                    QString* error );

// key is "name" or "section/name". Null when the key is absent.
QJsonValue jsonValueAt( const QJsonObject& object, const QString& key );
// Null removes the key.
void setJsonValueAt( QJsonObject* object,
                     const QString& key,
                     const QJsonValue& value );

// Writes a JsonFile or JsonKey target.
bool writeJsonTarget( const Target& target,
                      const QJsonValue& value,
                      QString* error );

// Every library folder listed in Steam's libraryfolders.vdf.
QStringList parseLibraryFolders( const QByteArray& vdf );

// Windows stores the GPU choice of a program as "GpuPreference=2;", next to
// other tokens that have to stay.
QString withGpuPreference( const QString& current, int preference );
} // namespace vrchat_performance
