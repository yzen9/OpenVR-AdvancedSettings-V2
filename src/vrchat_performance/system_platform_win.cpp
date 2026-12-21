// Keeps Windows.h from defining min() and max()
#ifndef NOMINMAX
#    define NOMINMAX
#endif
#include "system_platform.h"
#include "elevated_helper_win.h"
#include "json_file.h"
#include "nvidia_profile_win.h"
#include "perf_constants.h"
#include "perf_text.h"
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QJsonDocument>
#include <QProcess>
#include <QSet>
#include <QUuid>
#include <Windows.h>
#include <powrprof.h>
#include <tlhelp32.h>

namespace vrchat_performance
{
namespace
{
    // Default values of a power setting are stored per plan family. This is
    // the high performance family, which Ultimate Performance belongs to.
    constexpr GUID k_highPerformance
        = { 0x8c5e7fda,
            0xe8bf,
            0x4a96,
            { 0x9a, 0x85, 0xa6, 0xe2, 0x3a, 0x8c, 0x63, 0x5c } };

    QString systemMessage( LSTATUS code )
    {
        return PerfText::tr( "Windows error %1: %2" )
            .arg( code )
            .arg( qt_error_string( static_cast<int>( code ) ).trimmed() );
    }

    GUID guid( const QString& text )
    {
        return QUuid::fromString( text );
    }

    QString guidText( const GUID& value )
    {
        return QUuid( value ).toString( QUuid::WithoutBraces );
    }

    // ------------------------------------------------------------ registry
    HKEY registryRoot( const QString& path, std::wstring* key )
    {
        const auto slash = path.indexOf( '\\' );
        *key = path.mid( slash + 1 ).toStdWString();
        return path.startsWith( "HKLM\\" ) ? HKEY_LOCAL_MACHINE
                                           : HKEY_CURRENT_USER;
    }

    QJsonValue readRegistry( const Target& target, QString* error )
    {
        std::wstring key;
        const auto root = registryRoot( target.path, &key );
        const auto name = target.name.toStdWString();
        DWORD type = 0;
        DWORD size = 0;
        auto status = RegGetValueW( root,
                                    key.c_str(),
                                    name.c_str(),
                                    RRF_RT_REG_DWORD | RRF_RT_REG_SZ,
                                    &type,
                                    nullptr,
                                    &size );
        if ( status == ERROR_FILE_NOT_FOUND || status == ERROR_PATH_NOT_FOUND )
        {
            return QJsonValue::Null;
        }
        if ( status != ERROR_SUCCESS )
        {
            *error = systemMessage( status );
            return QJsonValue::Undefined;
        }
        if ( type == REG_DWORD )
        {
            DWORD number = 0;
            size = sizeof( number );
            status = RegGetValueW( root,
                                   key.c_str(),
                                   name.c_str(),
                                   RRF_RT_REG_DWORD,
                                   nullptr,
                                   &number,
                                   &size );
            if ( status == ERROR_SUCCESS )
            {
                return static_cast<qint64>( number );
            }
        }
        else
        {
            std::wstring text( size / sizeof( wchar_t ) + 1, L'\0' );
            size = static_cast<DWORD>( text.size() * sizeof( wchar_t ) );
            status = RegGetValueW( root,
                                   key.c_str(),
                                   name.c_str(),
                                   RRF_RT_REG_SZ,
                                   nullptr,
                                   text.data(),
                                   &size );
            if ( status == ERROR_SUCCESS )
            {
                return QString::fromWCharArray( text.c_str() );
            }
        }
        *error = systemMessage( status );
        return QJsonValue::Undefined;
    }

    bool writeRegistry( const Target& target,
                        const QJsonValue& value,
                        QString* error )
    {
        std::wstring key;
        const auto root = registryRoot( target.path, &key );
        const auto name = target.name.toStdWString();
        LSTATUS status = ERROR_SUCCESS;
        if ( value.isNull() )
        {
            status = RegDeleteKeyValueW( root, key.c_str(), name.c_str() );
            if ( status == ERROR_FILE_NOT_FOUND )
            {
                status = ERROR_SUCCESS;
            }
            if ( target.path == k_powerThrottling.path )
            {
                // This key usually doesn't exist. Refused by Windows, and
                // rightly so, when something else is stored in it.
                HKEY handle = nullptr;
                DWORD values = 1;
                DWORD keys = 1;
                if ( RegOpenKeyExW( root, key.c_str(), 0, KEY_READ, &handle )
                     == ERROR_SUCCESS )
                {
                    RegQueryInfoKeyW( handle,
                                      nullptr,
                                      nullptr,
                                      nullptr,
                                      &keys,
                                      nullptr,
                                      nullptr,
                                      &values,
                                      nullptr,
                                      nullptr,
                                      nullptr,
                                      nullptr );
                    RegCloseKey( handle );
                }
                if ( values == 0 && keys == 0 )
                {
                    RegDeleteKeyExW( root, key.c_str(), KEY_WOW64_64KEY, 0 );
                }
            }
        }
        else if ( value.isString() )
        {
            const auto text = value.toString().toStdWString();
            status = RegSetKeyValueW(
                root,
                key.c_str(),
                name.c_str(),
                REG_SZ,
                text.c_str(),
                static_cast<DWORD>( ( text.size() + 1 ) * sizeof( wchar_t ) ) );
        }
        else
        {
            const auto number = static_cast<DWORD>( value.toInteger() );
            status = RegSetKeyValueW( root,
                                      key.c_str(),
                                      name.c_str(),
                                      REG_DWORD,
                                      &number,
                                      sizeof( number ) );
        }
        if ( status != ERROR_SUCCESS )
        {
            *error = systemMessage( status );
        }
        return status == ERROR_SUCCESS;
    }

    // --------------------------------------------------------------- power
    QStringList powerSchemes()
    {
        QStringList schemes;
        for ( ULONG i = 0;; ++i )
        {
            GUID scheme = {};
            DWORD size = sizeof( scheme );
            if ( PowerEnumerate( nullptr,
                                 nullptr,
                                 nullptr,
                                 ACCESS_SCHEME,
                                 i,
                                 reinterpret_cast<UCHAR*>( &scheme ),
                                 &size )
                 != ERROR_SUCCESS )
            {
                break;
            }
            schemes.append( guidText( scheme ) );
        }
        return schemes;
    }

    QString activeScheme()
    {
        GUID* scheme = nullptr;
        if ( PowerGetActiveScheme( nullptr, &scheme ) != ERROR_SUCCESS )
        {
            return {};
        }
        const auto text = guidText( *scheme );
        LocalFree( scheme );
        return text;
    }

    QJsonValue readPowerValue( const Target& target, QString* error )
    {
        const auto scheme = guid( target.path );
        const auto group = guid( target.name.section( '/', 0, 0 ) );
        const auto setting = guid( target.name.section( '/', 1, 1 ) );
        DWORD number = 0;
        const auto status = PowerReadACValueIndex(
            nullptr, &scheme, &group, &setting, &number );
        if ( status == ERROR_SUCCESS )
        {
            return static_cast<qint64>( number );
        }
        // The plan of the module doesn't exist before the first run
        if ( !powerSchemes().contains( target.path ) )
        {
            return QJsonValue::Null;
        }
        *error = PerfText::tr( "This PC doesn't have this power setting." );
        return QJsonValue::Undefined;
    }

    bool writePowerValue( const Target& target,
                          const QJsonValue& value,
                          QString* error )
    {
        const auto scheme = guid( target.path );
        const auto group = guid( target.name.section( '/', 0, 0 ) );
        const auto setting = guid( target.name.section( '/', 1, 1 ) );
        auto number = static_cast<DWORD>( value.toInteger() );
        DWORD status = ERROR_SUCCESS;
        if ( value.isNull() )
        {
            status = PowerReadACDefaultIndex(
                nullptr, &k_highPerformance, &group, &setting, &number );
        }
        if ( status == ERROR_SUCCESS )
        {
            status = PowerWriteACValueIndex(
                nullptr, &scheme, &group, &setting, number );
        }
        // Windows only reads the values again when the plan is activated
        if ( status == ERROR_SUCCESS && activeScheme() == target.path )
        {
            status = PowerSetActiveScheme( nullptr, &scheme );
        }
        if ( status != ERROR_SUCCESS )
        {
            *error = systemMessage( static_cast<LSTATUS>( status ) );
        }
        return status == ERROR_SUCCESS;
    }

    bool writePowerScheme( const Target& target,
                           const QJsonValue& value,
                           QString* error )
    {
        const auto scheme = guid( target.path );
        const bool exists = powerSchemes().contains( target.path );
        DWORD status = ERROR_SUCCESS;
        if ( value.isNull() )
        {
            status = exists ? PowerDeleteScheme( nullptr, &scheme )
                            : ERROR_SUCCESS;
        }
        else if ( !exists )
        {
            const auto source = guid( k_ultimateTemplate );
            auto copy = scheme;
            auto* destination = &copy;
            status = PowerDuplicateScheme( nullptr, &source, &destination );
        }
        if ( status != ERROR_SUCCESS )
        {
            *error = systemMessage( static_cast<LSTATUS>( status ) );
        }
        return status == ERROR_SUCCESS;
    }

    // ---------------------------------------------------------- processes
    template <typename F> void eachProcess( F visit )
    {
        const auto snapshot = CreateToolhelp32Snapshot( TH32CS_SNAPPROCESS, 0 );
        if ( snapshot == INVALID_HANDLE_VALUE )
        {
            return;
        }
        PROCESSENTRY32W entry = {};
        entry.dwSize = sizeof( entry );
        for ( bool more = Process32FirstW( snapshot, &entry ); more;
              more = Process32NextW( snapshot, &entry ) )
        {
            visit( QString::fromWCharArray( entry.szExeFile ),
                   entry.th32ProcessID );
        }
        CloseHandle( snapshot );
    }

    QSet<DWORD> processIds( const QString& exeName )
    {
        QSet<DWORD> ids;
        eachProcess(
            [&]( const QString& name, DWORD id )
            {
                if ( name.compare( exeName, Qt::CaseInsensitive ) == 0 )
                {
                    ids.insert( id );
                }
            } );
        return ids;
    }

    bool runTool( const QString& tool, const QStringList& arguments )
    {
        wchar_t system[MAX_PATH] = {};
        GetSystemDirectoryW( system, MAX_PATH );
        QProcess process;
        process.setCreateProcessArgumentsModifier(
            []( QProcess::CreateProcessArguments* args )
            { args->flags |= CREATE_NO_WINDOW; } );
        process.start( QString::fromWCharArray( system ) + "\\" + tool,
                       arguments );
        return process.waitForFinished( 15000 )
               && process.exitStatus() == QProcess::NormalExit
               && process.exitCode() == 0;
    }
} // namespace

SystemPlatform::SystemPlatform() = default;
SystemPlatform::~SystemPlatform() = default;

QJsonValue SystemPlatform::read( const Target& target, QString* error )
{
    switch ( target.kind )
    {
    case Kind::PowerScheme:
        return powerSchemes().contains( target.path )
                   ? QJsonValue( true )
                   : QJsonValue( QJsonValue::Null );
    case Kind::PowerValue:
        return readPowerValue( target, error );
    case Kind::PowerActive:
        return activeScheme();
    case Kind::Registry:
        return readRegistry( target, error );
    case Kind::NvProfile:
        return nvidia::readProfile( error );
    case Kind::NvSetting:
        return nvidia::readSetting( target.name, error );
    case Kind::JsonFile:
        return QFile::exists( target.path ) ? QJsonValue( true )
                                            : QJsonValue( QJsonValue::Null );
    case Kind::JsonKey:
    {
        QJsonObject object;
        bool exists = false;
        return readJsonFile( target.path, &object, &exists, error )
                   ? jsonValueAt( object, target.name )
                   : QJsonValue( QJsonValue::Undefined );
    }
    }
    return QJsonValue::Undefined;
}

bool SystemPlatform::write( const Target& target,
                            const QJsonValue& value,
                            QString* error )
{
    if ( needsElevation( target ) && !isElevated() )
    {
        if ( !m_helper )
        {
            *error = PerfText::tr( "This setting needs administrator rights." );
            return false;
        }
        return m_helper->write( target, value, error );
    }
    switch ( target.kind )
    {
    case Kind::PowerScheme:
        return writePowerScheme( target, value, error );
    case Kind::PowerValue:
        return writePowerValue( target, value, error );
    case Kind::PowerActive:
    {
        const auto scheme = guid( value.toString() );
        const auto status = PowerSetActiveScheme( nullptr, &scheme );
        if ( status != ERROR_SUCCESS )
        {
            *error = systemMessage( static_cast<LSTATUS>( status ) );
        }
        return status == ERROR_SUCCESS;
    }
    case Kind::Registry:
        return writeRegistry( target, value, error );
    case Kind::NvProfile:
        return nvidia::writeProfile( value, error );
    case Kind::NvSetting:
        return nvidia::writeSetting( target.name, value, error );
    case Kind::JsonFile:
    case Kind::JsonKey:
        return writeJsonTarget( target, value, error );
    }
    return false;
}

bool SystemPlatform::isElevated()
{
    static const bool elevated = processIsElevated();
    return elevated;
}

bool SystemPlatform::processRunning( const QString& exeName )
{
    return !processIds( exeName ).isEmpty();
}

bool SystemPlatform::startHelper( QString* error )
{
    if ( isElevated() || m_helper )
    {
        return true;
    }
    auto helper = std::make_unique<ElevatedHelper>();
    if ( !helper->start( error ) )
    {
        return false;
    }
    m_helper = std::move( helper );
    return true;
}

void SystemPlatform::stopHelper()
{
    m_helper.reset();
}

bool SystemPlatform::createRestorePoint( QString* error )
{
    if ( isElevated() )
    {
        return createSystemRestorePoint( error );
    }
    if ( !m_helper )
    {
        *error = PerfText::tr( "This setting needs administrator rights." );
        return false;
    }
    return m_helper->createRestorePoint( error );
}

bool exportBackup( const Detection& machine,
                   const QString& folder,
                   QStringList* notes,
                   QString* error )
{
    const auto native = [&]( const QString& name )
    { return QDir::toNativeSeparators( folder + "/" + name ); };

    // The manifest already holds every value. These files are for people who
    // want to look at them or import them by hand.
    const struct
    {
        const char* key;
        const char* file;
    } keys[] = { { k_hags.path, "GraphicsDrivers.reg" },
                 { k_powerThrottling.path, "PowerThrottling.reg" },
                 { k_gameMode.path, "GameBar.reg" },
                 { k_gameDvr.path, "GameConfigStore.reg" },
                 { k_appCapture.path, "GameDVR.reg" },
                 { k_gpuPreferences, "UserGpuPreferences.reg" } };
    for ( const auto& entry : keys )
    {
        if ( !runTool( "reg.exe",
                       { "export", entry.key, native( entry.file ), "/y" } ) )
        {
            notes->append(
                PerfText::tr( "%1 doesn't exist yet, nothing to export." )
                    .arg( entry.key ) );
        }
    }
    if ( !runTool(
             "powercfg.exe",
             { "/export", native( "power-plan.pow" ), machine.activePlan } ) )
    {
        notes->append( PerfText::tr( "Windows didn't export the power plan. "
                                     "Its values are in the manifest." ) );
    }

    const struct
    {
        QString source;
        const char* file;
    } files[] = { { machine.vrchatConfig, "vrchat-config.json" },
                  { machine.steamVrSettings, "steamvr.vrsettings" } };
    for ( const auto& entry : files )
    {
        if ( QFile::exists( entry.source )
             && !QFile::copy( entry.source, folder + "/" + entry.file ) )
        {
            *error = PerfText::tr( "Can't copy %1." )
                         .arg( QDir::toNativeSeparators( entry.source ) );
            return false;
        }
    }
    if ( nvidia::available()
         && !writeJsonFile( folder + "/nvidia-vrchat-profile.json",
                            nvidia::exportProfile(),
                            error ) )
    {
        return false;
    }
    return true;
}

bool closeSteamVr()
{
    const auto ids = processIds( k_steamVrMonitor );
    struct Context
    {
        const QSet<DWORD>* ids;
        int sent;
    } context{ &ids, 0 };
    EnumWindows(
        []( HWND window, LPARAM parameter ) -> BOOL
        {
            auto* c = reinterpret_cast<Context*>( parameter );
            DWORD id = 0;
            GetWindowThreadProcessId( window, &id );
            if ( c->ids->contains( id ) && IsWindowVisible( window )
                 && PostMessageW( window, WM_CLOSE, 0, 0 ) )
            {
                ++c->sent;
            }
            return TRUE;
        },
        reinterpret_cast<LPARAM>( &context ) );
    return context.sent > 0;
}

CacheResult clearShaderCache( const QStringList& folders )
{
    CacheResult result;
    for ( const auto& folder : folders )
    {
        QDirIterator it( folder,
                         QDir::Files | QDir::Hidden | QDir::System,
                         QDirIterator::Subdirectories );
        while ( it.hasNext() )
        {
            it.next();
            const auto size = it.fileInfo().size();
            if ( QFile::remove( it.filePath() ) )
            {
                ++result.removed;
                result.freedMb += static_cast<double>( size ) / 1048576.0;
            }
            else
            {
                ++result.skipped;
            }
        }
    }
    return result;
}

PriorityResult raiseVrchatPriority( QString* error )
{
    const auto ids = processIds( k_vrchatProcess );
    if ( ids.isEmpty() )
    {
        return PriorityResult::NotRunning;
    }
    auto result = PriorityResult::AlreadySet;
    for ( const auto id : ids )
    {
        const auto process = OpenProcess(
            PROCESS_SET_INFORMATION | PROCESS_QUERY_LIMITED_INFORMATION,
            FALSE,
            id );
        if ( !process )
        {
            *error = systemMessage( static_cast<LSTATUS>( GetLastError() ) );
            return PriorityResult::Refused;
        }
        if ( GetPriorityClass( process ) != HIGH_PRIORITY_CLASS )
        {
            const bool set = SetPriorityClass( process, HIGH_PRIORITY_CLASS );
            const auto code = GetLastError();
            const bool checked
                = GetPriorityClass( process ) == HIGH_PRIORITY_CLASS;
            result = set && checked ? PriorityResult::Set
                                    : PriorityResult::Refused;
            if ( !set )
            {
                *error = systemMessage( static_cast<LSTATUS>( code ) );
            }
        }
        CloseHandle( process );
        if ( result == PriorityResult::Refused )
        {
            break;
        }
    }
    return result;
}

} // namespace vrchat_performance
