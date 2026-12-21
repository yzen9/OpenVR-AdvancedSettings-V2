#include "json_file.h"
#include "perf_text.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QRegularExpression>
#include <QSaveFile>

namespace vrchat_performance
{
bool readJsonFile( const QString& path,
                   QJsonObject* out,
                   bool* exists,
                   QString* error )
{
    *out = {};
    QFile file( path );
    *exists = file.exists();
    if ( !*exists )
    {
        return true;
    }
    if ( !file.open( QIODevice::ReadOnly ) )
    {
        *error
            = PerfText::tr( "Can't read %1: %2" )
                  .arg( QDir::toNativeSeparators( path ), file.errorString() );
        return false;
    }
    auto data = file.readAll();
    if ( data.startsWith( "\xEF\xBB\xBF" ) )
    {
        data.remove( 0, 3 );
    }
    if ( data.trimmed().isEmpty() )
    {
        return true;
    }
    QJsonParseError parseError;
    const auto document = QJsonDocument::fromJson( data, &parseError );
    if ( !document.isObject() )
    {
        *error = PerfText::tr( "%1 isn't valid JSON, it was left untouched." )
                     .arg( QDir::toNativeSeparators( path ) );
        return false;
    }
    *out = document.object();
    return true;
}

bool writeJsonFile( const QString& path,
                    const QJsonObject& object,
                    QString* error )
{
    QDir().mkpath( QFileInfo( path ).absolutePath() );
    QSaveFile file( path );
    const auto data = QJsonDocument( object ).toJson();
    if ( !file.open( QIODevice::WriteOnly ) || file.write( data ) != data.size()
         || !file.commit() )
    {
        *error
            = PerfText::tr( "Can't write %1: %2" )
                  .arg( QDir::toNativeSeparators( path ), file.errorString() );
        return false;
    }
    QJsonObject check;
    bool exists = false;
    if ( !readJsonFile( path, &check, &exists, error ) )
    {
        return false;
    }
    if ( check != object )
    {
        *error = PerfText::tr( "%1 changed while it was being written." )
                     .arg( QDir::toNativeSeparators( path ) );
        return false;
    }
    return true;
}

QJsonValue jsonValueAt( const QJsonObject& object, const QString& key )
{
    const auto slash = key.indexOf( '/' );
    if ( slash < 0 )
    {
        return object.contains( key ) ? object[key]
                                      : QJsonValue( QJsonValue::Null );
    }
    return jsonValueAt( object[key.left( slash )].toObject(),
                        key.mid( slash + 1 ) );
}

void setJsonValueAt( QJsonObject* object,
                     const QString& key,
                     const QJsonValue& value )
{
    const auto slash = key.indexOf( '/' );
    if ( slash >= 0 )
    {
        const auto section = key.left( slash );
        const bool existed = object->contains( section );
        auto child = object->value( section ).toObject();
        setJsonValueAt( &child, key.mid( slash + 1 ), value );
        if ( existed || !child.isEmpty() )
        {
            object->insert( section, child );
        }
        return;
    }
    if ( value.isNull() )
    {
        object->remove( key );
    }
    else
    {
        object->insert( key, value );
    }
}

bool writeJsonTarget( const Target& target,
                      const QJsonValue& value,
                      QString* error )
{
    QJsonObject object;
    bool exists = false;
    if ( !readJsonFile( target.path, &object, &exists, error ) )
    {
        return false;
    }
    if ( target.kind == Kind::JsonKey )
    {
        if ( !exists && value.isNull() )
        {
            return true;
        }
        setJsonValueAt( &object, target.name, value );
        return writeJsonFile( target.path, object, error );
    }
    if ( !value.isNull() )
    {
        return exists || writeJsonFile( target.path, object, error );
    }
    // Only a file with nothing left in it goes away
    return !exists || !object.isEmpty() || QFile::remove( target.path );
}

QStringList parseLibraryFolders( const QByteArray& vdf )
{
    static const QRegularExpression re(
        "^\\s*\"(?:path|\\d+)\"\\s+\"((?:[^\"\\\\]|\\\\.)*)\"\\s*$",
        QRegularExpression::MultilineOption
            | QRegularExpression::CaseInsensitiveOption );
    QStringList folders;
    auto it = re.globalMatch( QString::fromUtf8( vdf ) );
    while ( it.hasNext() )
    {
        auto path = it.next().captured( 1 );
        path.replace( "\\\\", "\\" );
        // The "apps" block of each library also has "<number>" "<size>" pairs
        static const QRegularExpression digits( "^\\d+$" );
        path.replace( QLatin1Char( '\\' ), QLatin1Char( '/' ) );
        if ( !path.isEmpty() && !digits.match( path ).hasMatch()
             && !folders.contains( path, Qt::CaseInsensitive ) )
        {
            folders.append( path );
        }
    }
    return folders;
}

QString withGpuPreference( const QString& current, int preference )
{
    QString result;
    const auto tokens = current.split( ';', Qt::SkipEmptyParts );
    for ( const auto& token : tokens )
    {
        if ( !token.trimmed().startsWith( "GpuPreference=",
                                          Qt::CaseInsensitive ) )
        {
            result += token + ";";
        }
    }
    return result + QString( "GpuPreference=%1;" ).arg( preference );
}

} // namespace vrchat_performance
