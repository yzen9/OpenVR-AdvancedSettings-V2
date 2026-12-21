// Keeps Windows.h from defining min() and max()
#ifndef NOMINMAX
#    define NOMINMAX
#endif
#include "nvidia_profile_win.h"
#include "perf_constants.h"
#include "perf_text.h"
#include <Windows.h>
#include <cstdint>
#include <cstring>
#include <memory>
#include <type_traits>

namespace vrchat_performance::nvidia
{
namespace
{
    // Declarations matching nvapi.h (github.com/NVIDIA/nvapi, MIT License),
    // limited to what is used here. See THIRD_PARTY_NOTICES.md.
    using NvU32 = std::uint32_t;
    using NvU16 = std::uint16_t;
    using Handle = void*;
    using UnicodeString = NvU16[2048];

    constexpr int k_ok = 0;
    constexpr int k_settingNotFound = -160;
    constexpr int k_profileNotFound = -163;
    constexpr int k_executableNotFound = -166;
    constexpr int k_pathAmbiguous = -182;

#pragma pack( push, 4 )
    struct BinarySetting
    {
        NvU32 length;
        std::uint8_t data[4096];
    };
    union SettingValue
    {
        NvU32 dword;
        BinarySetting binary;
        UnicodeString text;
    };
    struct DrsSetting
    {
        NvU32 version;
        UnicodeString name;
        NvU32 id;
        NvU32 type;
        NvU32 location;
        NvU32 isCurrentPredefined;
        NvU32 isPredefinedValid;
        SettingValue predefined;
        SettingValue current;
    };
    struct DrsApplication
    {
        NvU32 version;
        NvU32 isPredefined;
        UnicodeString appName;
        UnicodeString friendlyName;
        UnicodeString launcher;
        UnicodeString fileInFolder;
        NvU32 flags;
        UnicodeString commandLine;
    };
    struct DrsProfile
    {
        NvU32 version;
        UnicodeString name;
        NvU32 gpuSupport;
        NvU32 isPredefined;
        NvU32 applicationCount;
        NvU32 settingCount;
    };
#pragma pack( pop )
    // Sizes of the originals, the driver checks them
    static_assert( sizeof( DrsSetting ) == 12320 );
    static_assert( sizeof( DrsApplication ) == 20492 );
    static_assert( sizeof( DrsProfile ) == 4116 );

    template <typename T> constexpr NvU32 version( NvU32 number )
    {
        return static_cast<NvU32>( sizeof( T ) ) | ( number << 16 );
    }

    struct Api
    {
        int( __cdecl* initialize )() = nullptr;
        int( __cdecl* errorMessage )( int, char* ) = nullptr;
        int( __cdecl* createSession )( Handle* ) = nullptr;
        int( __cdecl* destroySession )( Handle ) = nullptr;
        int( __cdecl* loadSettings )( Handle ) = nullptr;
        int( __cdecl* saveSettings )( Handle ) = nullptr;
        int( __cdecl* createProfile )( Handle, DrsProfile*, Handle* ) = nullptr;
        int( __cdecl* deleteProfile )( Handle, Handle ) = nullptr;
        int( __cdecl* profileInfo )( Handle, Handle, DrsProfile* ) = nullptr;
        int( __cdecl* findProfile )( Handle, NvU16*, Handle* ) = nullptr;
        int( __cdecl* createApplication )( Handle, Handle, DrsApplication* )
            = nullptr;
        int( __cdecl* deleteApplication )( Handle, Handle, NvU16* ) = nullptr;
        int( __cdecl* findApplication )( Handle,
                                         NvU16*,
                                         Handle*,
                                         DrsApplication* ) = nullptr;
        int( __cdecl* setSetting )( Handle, Handle, DrsSetting* ) = nullptr;
        int( __cdecl* getSetting )( Handle, Handle, NvU32, DrsSetting* )
            = nullptr;
        int( __cdecl* settingName )( NvU32, UnicodeString* ) = nullptr;
        int( __cdecl* deleteSetting )( Handle, Handle, NvU32 ) = nullptr;
        int( __cdecl* restoreSetting )( Handle, Handle, NvU32 ) = nullptr;
        bool ready = false;
    };

    Api load()
    {
        Api api;
        const auto library = LoadLibraryExW(
            L"nvapi64.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32 );
        if ( !library )
        {
            return api;
        }
        using Query = void*( __cdecl* ) ( NvU32 );
        const auto query = reinterpret_cast<Query>( reinterpret_cast<void*>(
            GetProcAddress( library, "nvapi_QueryInterface" ) ) );
        if ( !query )
        {
            return api;
        }
        bool complete = true;
        const auto get = [&]( auto& function, NvU32 id )
        {
            function = reinterpret_cast<std::decay_t<decltype( function )>>(
                query( id ) );
            complete = complete && function != nullptr;
        };
        get( api.initialize, 0x0150e828 );
        get( api.errorMessage, 0x6c2d048c );
        get( api.createSession, 0x0694d52e );
        get( api.destroySession, 0xdad9cff8 );
        get( api.loadSettings, 0x375dbd6b );
        get( api.saveSettings, 0xfcbc7e14 );
        get( api.createProfile, 0xcc176068 );
        get( api.deleteProfile, 0x17093206 );
        get( api.profileInfo, 0x61cd6fd6 );
        get( api.findProfile, 0x7e4a9a0b );
        get( api.createApplication, 0x4347a9de );
        get( api.deleteApplication, 0x2c694bc6 );
        get( api.findApplication, 0xeee566b2 );
        get( api.setSetting, 0x577dd202 );
        get( api.getSetting, 0x73bf8338 );
        get( api.settingName, 0xd61cbe6e );
        get( api.deleteSetting, 0xe4a26362 );
        get( api.restoreSetting, 0x53f0381e );
        api.ready = complete && api.initialize() == k_ok;
        return api;
    }

    const Api& api()
    {
        static const Api instance = load();
        return instance;
    }

    QString message( int status )
    {
        char text[64] = {};
        if ( api().errorMessage )
        {
            api().errorMessage( status, text );
        }
        return PerfText::tr( "The NVIDIA driver answered: %1" )
            .arg( text[0] ? QString::fromLatin1( text )
                          : QString::number( status ) );
    }

    void assign( UnicodeString& destination, const wchar_t* text )
    {
        std::memset( destination, 0, sizeof( destination ) );
        for ( std::size_t i = 0; text[i] != 0 && i < 2047; ++i )
        {
            destination[i] = static_cast<NvU16>( text[i] );
        }
    }

    // One loaded copy of the driver settings
    class Session
    {
    public:
        explicit Session( QString* error )
        {
            if ( !api().ready )
            {
                *error = PerfText::tr( "The NVIDIA driver interface isn't "
                                       "available." );
                return;
            }
            int status = api().createSession( &m_handle );
            if ( status == k_ok )
            {
                status = api().loadSettings( m_handle );
            }
            if ( status != k_ok )
            {
                *error = message( status );
                return;
            }
            m_ok = true;
        }
        ~Session()
        {
            if ( m_handle )
            {
                api().destroySession( m_handle );
            }
        }
        Session( const Session& ) = delete;
        Session& operator=( const Session& ) = delete;

        bool ok() const
        {
            return m_ok;
        }
        Handle handle() const
        {
            return m_handle;
        }
        bool save( QString* error ) const
        {
            const int status = api().saveSettings( m_handle );
            if ( status != k_ok )
            {
                *error = message( status );
            }
            return status == k_ok;
        }

        // Profile holding vrchat.exe. Null without an error when there is
        // none.
        Handle vrchatProfile( QString* error ) const
        {
            auto application = std::make_unique<DrsApplication>();
            application->version = version<DrsApplication>( 4 );
            UnicodeString name;
            assign( name, L"vrchat.exe" );
            Handle profile = nullptr;
            const int status = api().findApplication(
                m_handle, name, &profile, application.get() );
            if ( status == k_ok )
            {
                return profile;
            }
            if ( status == k_pathAmbiguous )
            {
                *error = PerfText::tr( "Several NVIDIA profiles contain "
                                       "vrchat.exe. Keep one in the NVIDIA "
                                       "Control Panel, then try again." );
            }
            else if ( status != k_executableNotFound )
            {
                *error = message( status );
            }
            return nullptr;
        }

        Handle namedProfile( QString* error ) const
        {
            UnicodeString name;
            assign( name, L"VRChat" );
            Handle profile = nullptr;
            const int status = api().findProfile( m_handle, name, &profile );
            if ( status != k_ok && status != k_profileNotFound )
            {
                *error = message( status );
            }
            return status == k_ok ? profile : nullptr;
        }

    private:
        Handle m_handle = nullptr;
        bool m_ok = false;
    };

    bool report( int status, QString* error )
    {
        if ( status != k_ok )
        {
            *error = message( status );
        }
        return status == k_ok;
    }
} // namespace

bool available()
{
    return api().ready;
}

QJsonValue readProfile( QString* error )
{
    const Session session( error );
    if ( !session.ok() )
    {
        return QJsonValue::Undefined;
    }
    if ( session.vrchatProfile( error ) )
    {
        return true;
    }
    const auto named
        = error->isEmpty() ? session.namedProfile( error ) : nullptr;
    if ( !error->isEmpty() )
    {
        return QJsonValue::Undefined;
    }
    return named ? QJsonValue( k_nvProfileOnly )
                 : QJsonValue( QJsonValue::Null );
}

bool writeProfile( const QJsonValue& value, QString* error )
{
    const Session session( error );
    if ( !session.ok() )
    {
        return false;
    }
    const auto current = session.vrchatProfile( error );
    if ( !error->isEmpty() )
    {
        return false;
    }
    UnicodeString application;
    assign( application, L"vrchat.exe" );

    if ( value == QJsonValue( true ) )
    {
        if ( current )
        {
            return true;
        }
        auto profile = session.namedProfile( error );
        if ( !error->isEmpty() )
        {
            return false;
        }
        if ( !profile )
        {
            DrsProfile info = {};
            info.version = version<DrsProfile>( 1 );
            assign( info.name, L"VRChat" );
            if ( !report(
                     api().createProfile( session.handle(), &info, &profile ),
                     error ) )
            {
                return false;
            }
        }
        auto entry = std::make_unique<DrsApplication>();
        std::memset( entry.get(), 0, sizeof( DrsApplication ) );
        entry->version = version<DrsApplication>( 4 );
        assign( entry->appName, L"vrchat.exe" );
        assign( entry->friendlyName, L"VRChat" );
        return report( api().createApplication(
                           session.handle(), profile, entry.get() ),
                       error )
               && session.save( error );
    }
    if ( !current )
    {
        return true;
    }
    if ( value.isNull() )
    {
        // Only a profile that holds nothing but VRChat, never one of NVIDIA's
        DrsProfile info = {};
        info.version = version<DrsProfile>( 1 );
        if ( !report( api().profileInfo( session.handle(), current, &info ),
                      error ) )
        {
            return false;
        }
        if ( info.isPredefined == 0 && info.applicationCount <= 1 )
        {
            return report( api().deleteProfile( session.handle(), current ),
                           error )
                   && session.save( error );
        }
    }
    return report( api().deleteApplication(
                       session.handle(), current, application ),
                   error )
           && session.save( error );
}

QJsonValue readSetting( const QString& id, QString* error )
{
    const auto number = id.toUInt( nullptr, 16 );
    const Session session( error );
    if ( !session.ok() )
    {
        return QJsonValue::Undefined;
    }
    UnicodeString name = {};
    if ( api().settingName( number, &name ) != k_ok )
    {
        *error = PerfText::tr( "This NVIDIA driver doesn't know setting %1." )
                     .arg( id );
        return QJsonValue::Undefined;
    }
    const auto profile = session.vrchatProfile( error );
    if ( !profile )
    {
        return error->isEmpty() ? QJsonValue( QJsonValue::Null )
                                : QJsonValue( QJsonValue::Undefined );
    }
    auto setting = std::make_unique<DrsSetting>();
    std::memset( setting.get(), 0, sizeof( DrsSetting ) );
    setting->version = version<DrsSetting>( 1 );
    const int status
        = api().getSetting( session.handle(), profile, number, setting.get() );
    if ( status == k_settingNotFound )
    {
        return QJsonValue::Null;
    }
    if ( status != k_ok )
    {
        *error = message( status );
        return QJsonValue::Undefined;
    }
    // Anything but 0 means the value is inherited from the global profile
    if ( setting->location != 0 )
    {
        return QJsonValue::Null;
    }
    return static_cast<qint64>( setting->current.dword );
}

bool writeSetting( const QString& id, const QJsonValue& value, QString* error )
{
    const auto number = id.toUInt( nullptr, 16 );
    const Session session( error );
    if ( !session.ok() )
    {
        return false;
    }
    const auto profile = session.vrchatProfile( error );
    if ( !profile )
    {
        if ( value.isNull() && error->isEmpty() )
        {
            return true;
        }
        if ( error->isEmpty() )
        {
            *error = PerfText::tr( "vrchat.exe has no NVIDIA profile." );
        }
        return false;
    }
    if ( value.isNull() )
    {
        // Back to NVIDIA's own value if the profile ships with one
        int status = api().restoreSetting( session.handle(), profile, number );
        if ( status != k_ok )
        {
            status = api().deleteSetting( session.handle(), profile, number );
        }
        if ( status != k_settingNotFound && !report( status, error ) )
        {
            return false;
        }
        return session.save( error );
    }
    auto setting = std::make_unique<DrsSetting>();
    std::memset( setting.get(), 0, sizeof( DrsSetting ) );
    setting->version = version<DrsSetting>( 1 );
    setting->id = number;
    setting->current.dword = static_cast<NvU32>( value.toInteger() );
    return report( api().setSetting( session.handle(), profile, setting.get() ),
                   error )
           && session.save( error );
}

QJsonObject exportProfile()
{
    QString error;
    const auto profile = readProfile( &error );
    QJsonObject settings;
    for ( const auto* id : { k_nvPowerMode,
                             k_nvVsync,
                             k_nvTextureQuality,
                             k_nvAntialiasing,
                             k_nvAnisotropic } )
    {
        QString settingError;
        const auto value = readSetting( id, &settingError );
        settings[id] = value.isUndefined() ? QJsonValue( settingError ) : value;
    }
    return { { "application", "vrchat.exe" },
             { "profile",
               profile.isUndefined() ? QJsonValue( error ) : profile },
             { "settings", settings } };
}

} // namespace vrchat_performance::nvidia
