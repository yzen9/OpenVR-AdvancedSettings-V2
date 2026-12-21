// Keeps Windows.h from defining min() and max()
#ifndef NOMINMAX
#    define NOMINMAX
#endif
// winsock2.h has to come before Windows.h
#include <winsock2.h>
#include <iphlpapi.h>
#include <Windows.h>
#include <dxgi.h>
#include <powrprof.h>
#include <winternl.h>

#include "elevated_helper_win.h"
#include "json_file.h"
#include "nvidia_profile_win.h"
#include "perf_constants.h"
#include "system_platform.h"
#include <QDir>
#include <QDirIterator>
#include <QElapsedTimer>
#include <QFile>
#include <QHash>
#include <QRegularExpression>
#include <QSettings>
#include <QStorageInfo>
#include <QThread>
#include <QUuid>
#include <algorithm>
#include <cstddef>

namespace vrchat_performance
{
namespace
{
    constexpr double k_gigabyte = 1073741824.0;

    QString registryText( HKEY root, const wchar_t* key, const wchar_t* name )
    {
        wchar_t text[1024] = {};
        DWORD size = sizeof( text );
        return RegGetValueW( root,
                             key,
                             name,
                             RRF_RT_REG_SZ | RRF_SUBKEY_WOW6464KEY,
                             nullptr,
                             text,
                             &size )
                       == ERROR_SUCCESS
                   ? QString::fromWCharArray( text ).trimmed()
                   : QString();
    }

    QString environment( const char* name )
    {
        return QDir::fromNativeSeparators( qEnvironmentVariable( name ) );
    }

    QString existing( const QString& path )
    {
        return QFile::exists( path ) ? path : QString();
    }

    // Installed program whose name contains the text, with its folder.
    bool installedProgram( const QString& text, QString* folder )
    {
        for ( const auto* root :
              { "HKEY_LOCAL_MACHINE\\SOFTWARE\\Microsoft\\Windows\\"
                "CurrentVersion\\Uninstall",
                "HKEY_LOCAL_MACHINE\\SOFTWARE\\WOW6432Node\\Microsoft\\"
                "Windows\\CurrentVersion\\Uninstall",
                "HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\"
                "CurrentVersion\\Uninstall" } )
        {
            QSettings uninstall( root, QSettings::Registry64Format );
            const auto programs = uninstall.childGroups();
            for ( const auto& program : programs )
            {
                const auto name
                    = uninstall.value( program + "/DisplayName" ).toString();
                if ( name.contains( text, Qt::CaseInsensitive ) )
                {
                    *folder = QDir::fromNativeSeparators(
                        uninstall.value( program + "/InstallLocation" )
                            .toString() );
                    return true;
                }
            }
        }
        return false;
    }

    void detectWindows( Detection* m )
    {
        const auto* key = L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion";
        m->windows = true;
        m->elevated = processIsElevated();
        m->build
            = registryText( HKEY_LOCAL_MACHINE, key, L"CurrentBuildNumber" )
                  .toInt();
        m->osName = QString( "Windows %1 %2" )
                        .arg( m->build >= 22000 ? "11" : "10",
                              registryText(
                                  HKEY_LOCAL_MACHINE, key, L"DisplayVersion" ) )
                        .trimmed();
    }

    // Name as stored, for example "@powrprof.dll,-18,Ultimate Performance".
    // It is the same in every display language.
    QString storedPlanName( const QString& plan )
    {
        const auto key = QString( "SYSTEM\\CurrentControlSet\\Control\\Power\\"
                                  "User\\PowerSchemes\\%1" )
                             .arg( plan )
                             .toStdWString();
        wchar_t text[512] = {};
        DWORD size = sizeof( text );
        return RegGetValueW( HKEY_LOCAL_MACHINE,
                             key.c_str(),
                             L"FriendlyName",
                             RRF_RT_REG_SZ | RRF_RT_REG_EXPAND_SZ
                                 | RRF_NOEXPAND,
                             nullptr,
                             text,
                             &size )
                       == ERROR_SUCCESS
                   ? QString::fromWCharArray( text )
                   : QString();
    }

    void detectPower( Detection* m )
    {
        GUID* active = nullptr;
        if ( PowerGetActiveScheme( nullptr, &active ) == ERROR_SUCCESS )
        {
            m->activePlan = QUuid( *active ).toString( QUuid::WithoutBraces );
            wchar_t name[256] = {};
            DWORD size = sizeof( name );
            if ( PowerReadFriendlyName( nullptr,
                                        active,
                                        nullptr,
                                        nullptr,
                                        reinterpret_cast<UCHAR*>( name ),
                                        &size )
                 == ERROR_SUCCESS )
            {
                m->activePlanName = QString::fromWCharArray( name );
            }
            LocalFree( active );
        }
        const auto templateName = storedPlanName( k_ultimateTemplate );
        QString copy;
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
            const auto plan = QUuid( scheme ).toString( QUuid::WithoutBraces );
            m->ryzenPlan = m->ryzenPlan || plan == k_ryzenBalancedPlan;
            const auto stored = storedPlanName( plan );
            const bool ultimate
                = plan == k_ownUltimatePlan || plan == k_ultimateTemplate
                  || ( !templateName.isEmpty() && stored == templateName )
                  || stored.endsWith( ",Ultimate Performance" );
            // The active copy wins when there are several
            if ( ultimate && ( copy.isEmpty() || plan == m->activePlan ) )
            {
                copy = plan;
            }
        }
        m->ultimatePlan = copy;
    }

    void detectProcessor( Detection* m )
    {
        const auto* key = L"HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0";
        m->cpuName
            = registryText( HKEY_LOCAL_MACHINE, key, L"ProcessorNameString" );
        const auto vendor
            = registryText( HKEY_LOCAL_MACHINE, key, L"VendorIdentifier" );
        m->cpuVendor = vendor == "AuthenticAMD"   ? "AMD"
                       : vendor == "GenuineIntel" ? "Intel"
                                                  : QString();
        m->threads = static_cast<int>(
            GetActiveProcessorCount( ALL_PROCESSOR_GROUPS ) );
        DWORD size = 0;
        GetLogicalProcessorInformationEx(
            RelationProcessorCore, nullptr, &size );
        QByteArray buffer( static_cast<qsizetype>( size ), '\0' );
        auto* data = reinterpret_cast<SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX*>(
            buffer.data() );
        if ( GetLogicalProcessorInformationEx(
                 RelationProcessorCore, data, &size ) )
        {
            for ( DWORD offset = 0; offset < size; ++m->cores )
            {
                offset += reinterpret_cast<
                              SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX*>(
                              buffer.data() + offset )
                              ->Size;
            }
        }
        m->x3d = m->cpuVendor == "AMD" && m->cpuName.contains( "X3D" );
        m->dualCcdX3d = m->x3d && m->cores > 8;
        QString folder;
        m->amdChipsetDriver
            = m->cpuVendor == "AMD"
              && ( installedProgram( "AMD Chipset Software", &folder )
                   || installedProgram( "AMD_Chipset_Drivers", &folder ) );
    }

    void detectGraphics( Detection* m )
    {
        IDXGIFactory1* factory = nullptr;
        if ( FAILED( CreateDXGIFactory1( IID_PPV_ARGS( &factory ) ) ) )
        {
            return;
        }
        QList<qint64> seen;
        IDXGIAdapter1* adapter = nullptr;
        for ( UINT i = 0; factory->EnumAdapters1( i, &adapter ) == S_OK; ++i )
        {
            DXGI_ADAPTER_DESC1 description = {};
            adapter->GetDesc1( &description );
            LARGE_INTEGER driver = {};
            adapter->CheckInterfaceSupport( __uuidof( IDXGIDevice ), &driver );
            adapter->Release();
            const auto luid
                = ( static_cast<qint64>( description.AdapterLuid.HighPart )
                    << 32 )
                  | description.AdapterLuid.LowPart;
            if ( ( description.Flags & DXGI_ADAPTER_FLAG_SOFTWARE ) != 0
                 || description.VendorId == 0x1414 || seen.contains( luid ) )
            {
                continue;
            }
            seen.append( luid );
            GpuInfo gpu;
            gpu.name = QString::fromWCharArray( description.Description );
            gpu.vendor = description.VendorId;
            gpu.vram = description.DedicatedVideoMemory;
            gpu.driver = QString( "%1.%2.%3.%4" )
                             .arg( HIWORD( driver.HighPart ) )
                             .arg( LOWORD( driver.HighPart ) )
                             .arg( HIWORD( driver.LowPart ) )
                             .arg( LOWORD( driver.LowPart ) );
            static const QRegularExpression amdIntegrated(
                "Radeon(\\(TM\\))?( RX)?( Vega)? (Graphics|\\d+M|Vega \\d+ "
                "Graphics)$" );
            if ( gpu.vendor == 0x10DE )
            {
                m->nvidia = true;
                // 32.0.16.1742 is driver 617.42
                const auto digits = QString( "%1%2" )
                                        .arg( HIWORD( driver.LowPart ) % 10 )
                                        .arg( LOWORD( driver.LowPart ),
                                              4,
                                              10,
                                              QLatin1Char( '0' ) );
                gpu.driver = digits.left( 3 ) + "." + digits.mid( 3 );
            }
            else if ( gpu.vendor == 0x1002 )
            {
                gpu.integrated = gpu.name.contains( amdIntegrated )
                                 || gpu.vram < ( 1ull << 30 );
            }
            else if ( gpu.vendor == 0x8086 )
            {
                gpu.integrated = !gpu.name.contains( "Arc" );
            }
            m->igpu = m->igpu || gpu.integrated;
            m->gpus.append( gpu );
        }
        factory->Release();
        m->nvapi = m->nvidia && nvidia::available();
    }

    void detectNetwork( Detection* m )
    {
        // Interface Windows uses to reach the Internet. Nothing is sent.
        DWORD best = 0;
        const bool routed = GetBestInterface( 0x08080808, &best ) == NO_ERROR;
        ULONG size = 32768;
        QByteArray buffer;
        ULONG status = ERROR_BUFFER_OVERFLOW;
        IP_ADAPTER_ADDRESSES* adapters = nullptr;
        for ( int i = 0; i < 3 && status == ERROR_BUFFER_OVERFLOW; ++i )
        {
            buffer.resize( static_cast<qsizetype>( size ) );
            adapters = reinterpret_cast<IP_ADAPTER_ADDRESSES*>( buffer.data() );
            status = GetAdaptersAddresses( AF_UNSPEC,
                                           GAA_FLAG_SKIP_ANYCAST
                                               | GAA_FLAG_SKIP_MULTICAST
                                               | GAA_FLAG_SKIP_DNS_SERVER,
                                           nullptr,
                                           adapters,
                                           &size );
        }
        if ( status != NO_ERROR )
        {
            return;
        }
        for ( auto* a = adapters; a; a = a->Next )
        {
            const auto description = QString::fromWCharArray( a->Description );
            const bool wifi = a->IfType == IF_TYPE_IEEE80211;
            m->wifiAdapter = m->wifiAdapter
                             || ( wifi && !description.contains( "Virtual" ) );
            if ( routed && a->IfIndex == best )
            {
                m->networkName = description;
                m->network = wifi                                   ? "wifi"
                             : a->IfType == IF_TYPE_ETHERNET_CSMACD ? "ethernet"
                                                                    : QString();
            }
        }
    }

    void detectSoftware( Detection* m )
    {
        auto steam = registryText(
            HKEY_CURRENT_USER, L"Software\\Valve\\Steam", L"SteamPath" );
        steam = QDir::fromNativeSeparators( steam );
        if ( !steam.isEmpty() )
        {
            m->steamPath = steam;
            QStringList libraries{ steam };
            QFile file( steam + "/steamapps/libraryfolders.vdf" );
            if ( file.open( QIODevice::ReadOnly ) )
            {
                libraries += parseLibraryFolders( file.readAll() );
            }
            for ( const auto& library : libraries )
            {
                const auto common = library + "/steamapps/common/";
                const auto steamVr = common + "SteamVR/bin/win64/";
                if ( m->vrchatExe.isEmpty() )
                {
                    m->vrchatExe = existing( common + "VRChat/VRChat.exe" );
                }
                if ( m->vrserverExe.isEmpty() )
                {
                    m->vrserverExe = existing( steamVr + "vrserver.exe" );
                    m->vrcompositorExe
                        = existing( steamVr + "vrcompositor.exe" );
                    QJsonObject defaults;
                    bool exists = false;
                    QString error;
                    readJsonFile( common
                                      + "SteamVR/resources/settings/"
                                        "default.vrsettings",
                                  &defaults,
                                  &exists,
                                  &error );
                    m->steamVrDefaults = defaults["steamvr"].toObject();
                }
            }
            m->steamVrSettings
                = existing( steam + "/config/steamvr.vrsettings" );
            QJsonObject user;
            bool exists = false;
            QString error;
            readJsonFile( m->steamVrSettings, &user, &exists, &error );
            m->steamVrUserKeys = user["steamvr"].toObject().keys();
        }

        const auto profile = environment( "USERPROFILE" );
        const auto vrchat = profile + "/AppData/LocalLow/VRChat/VRChat";
        m->vrchatConfig = vrchat + "/config.json";
        QJsonObject config;
        bool exists = false;
        QString error;
        readJsonFile( m->vrchatConfig, &config, &exists, &error );
        // The cache can be on another drive
        const auto cache = config["cache_directory"].toString();
        QStorageInfo drive( cache.isEmpty() ? profile : cache );
        if ( !drive.isValid() )
        {
            drive.setPath( profile );
        }
        m->cacheDriveFreeGb
            = static_cast<double>( drive.bytesAvailable() ) / k_gigabyte;

        const auto local = environment( "LOCALAPPDATA" );
        for ( const auto& folder :
              { local + "/NVIDIA/DXCache",
                profile
                    + "/AppData/LocalLow/NVIDIA/PerDriverVersion/"
                      "DXCache" } )
        {
            if ( !m->nvidia || !QDir( folder ).exists() )
            {
                continue;
            }
            m->dxCacheFolders.append( folder );
            QDirIterator it(
                folder, QDir::Files, QDirIterator::Subdirectories );
            while ( it.hasNext() )
            {
                it.next();
                m->dxCacheMb
                    += static_cast<double>( it.fileInfo().size() ) / 1048576.0;
            }
        }
    }

    // PICO Connect has no documented configuration file. Its files are only
    // listed, never opened for writing.
    void detectPico( Detection* m )
    {
        QString folder;
        installedProgram( "PICO Connect", &folder );
        const auto local = environment( "LOCALAPPDATA" );
        const auto roaming = environment( "APPDATA" );
        for ( const auto& candidate :
              { folder,
                environment( "ProgramFiles" ) + "/PICO Connect",
                local + "/Programs/PICO Connect" } )
        {
            if ( m->picoFolder.isEmpty() && !candidate.isEmpty()
                 && QDir( candidate ).exists() )
            {
                m->picoFolder = candidate;
            }
        }
        QStringList folders;
        for ( const auto& root : { roaming, local } )
        {
            const auto names = QDir( root ).entryList(
                { "*pico*" }, QDir::Dirs | QDir::NoDotAndDotDot );
            for ( const auto& name : names )
            {
                folders.append( root + "/" + name );
            }
        }
        if ( !m->picoFolder.isEmpty() )
        {
            folders.append( m->picoFolder );
        }
        static const QStringList filters{ "*.json", "*.ini",  "*.cfg",
                                          "*.conf", "*.xml",  "*.yaml",
                                          "*.db",   "*.toml", "*.config" };
        for ( const auto& start : folders )
        {
            QDirIterator it( start,
                             filters,
                             QDir::Files | QDir::NoSymLinks,
                             QDirIterator::Subdirectories );
            while ( it.hasNext() && m->picoFiles.size() < 40 )
            {
                const auto path = it.next();
                if ( !path.contains( "/node_modules/" )
                     && !path.contains( "/locales/" ) )
                {
                    m->picoFiles.append( QDir::toNativeSeparators( path ) );
                }
            }
        }
    }

    // ----------------------------------------------------------- processes
    struct ProcessTime
    {
        QString name;
        qint64 time = 0; // 100 ns units, user and kernel
    };

    // Start of SYSTEM_PROCESS_INFORMATION with the fields winternl.h hides,
    // as documented for NtQuerySystemInformation.
    struct ProcessRecord
    {
        ULONG nextEntryOffset;
        ULONG numberOfThreads;
        LARGE_INTEGER workingSetPrivateSize;
        ULONG hardFaultCount;
        ULONG numberOfThreadsHighWatermark;
        ULONGLONG cycleTime;
        LARGE_INTEGER createTime;
        LARGE_INTEGER userTime;
        LARGE_INTEGER kernelTime;
        UNICODE_STRING imageName;
        LONG basePriority;
        HANDLE uniqueProcessId;
    };
    static_assert( offsetof( ProcessRecord, imageName ) == 56 );
    static_assert( offsetof( ProcessRecord, uniqueProcessId ) == 80 );

    // Same source as the Task Manager. It needs no access to the processes.
    QHash<quintptr, ProcessTime> processTimes()
    {
        QHash<quintptr, ProcessTime> result;
        QByteArray buffer( 1 << 20, '\0' );
        ULONG needed = 0;
        NTSTATUS status = 0;
        for ( int i = 0; i < 5; ++i )
        {
            status
                = NtQuerySystemInformation( SystemProcessInformation,
                                            buffer.data(),
                                            static_cast<ULONG>( buffer.size() ),
                                            &needed );
            if ( status >= 0 )
            {
                break;
            }
            buffer.resize( static_cast<qsizetype>( needed ) + ( 1 << 18 ) );
        }
        if ( status < 0 )
        {
            return result;
        }
        const char* position = buffer.constData();
        for ( ;; )
        {
            const auto* entry
                = reinterpret_cast<const ProcessRecord*>( position );
            const auto id
                = reinterpret_cast<quintptr>( entry->uniqueProcessId );
            if ( id != 0 )
            {
                result.insert(
                    id,
                    { entry->imageName.Buffer
                          ? QString::fromWCharArray( entry->imageName.Buffer,
                                                     entry->imageName.Length
                                                         / 2 )
                          : QStringLiteral( "System" ),
                      entry->userTime.QuadPart + entry->kernelTime.QuadPart } );
            }
            if ( entry->nextEntryOffset == 0 )
            {
                break;
            }
            position += entry->nextEntryOffset;
        }
        return result;
    }
} // namespace

void measureLoad( Detection* machine )
{
    machine->topProcesses.clear();
    machine->cpuLoad = 0;
    machine->cpuBackground = 0;
    const auto before = processTimes();
    QElapsedTimer timer;
    timer.start();
    QThread::msleep( 1000 );
    const auto after = processTimes();
    const double span = static_cast<double>( timer.nsecsElapsed() ) / 100.0
                        * std::max( 1, machine->threads );
    QHash<QString, double> byName;
    for ( auto it = after.begin(); it != after.end(); ++it )
    {
        const auto old = before.constFind( it.key() );
        if ( old != before.constEnd() && old->name == it->name )
        {
            byName[it->name]
                += static_cast<double>( it->time - old->time ) / span * 100.0;
        }
    }
    machine->steamVrRunning = false;
    machine->vrchatRunning = false;
    machine->picoRunning = false;
    for ( const auto& process : after )
    {
        const auto is = [&]( const char* name )
        { return process.name.compare( name, Qt::CaseInsensitive ) == 0; };
        machine->steamVrRunning = machine->steamVrRunning
                                  || is( k_steamVrServer )
                                  || is( k_steamVrMonitor );
        machine->vrchatRunning
            = machine->vrchatRunning || is( k_vrchatProcess );
        machine->picoRunning
            = machine->picoRunning
              || process.name.startsWith( "PICO Connect", Qt::CaseInsensitive );
    }
    for ( auto it = byName.begin(); it != byName.end(); ++it )
    {
        machine->cpuLoad += it.value();
        if ( it.key().compare( k_vrchatProcess, Qt::CaseInsensitive ) != 0 )
        {
            machine->cpuBackground += it.value();
        }
        machine->topProcesses.append( { it.key(), it.value() } );
    }
    std::sort( machine->topProcesses.begin(),
               machine->topProcesses.end(),
               []( const ProcessLoad& a, const ProcessLoad& b )
               { return a.cpu > b.cpu; } );
    machine->topProcesses.resize(
        std::min<qsizetype>( 5, machine->topProcesses.size() ) );

    MEMORYSTATUSEX memory = {};
    memory.dwLength = sizeof( memory );
    if ( GlobalMemoryStatusEx( &memory ) )
    {
        machine->ramTotalGb
            = static_cast<double>( memory.ullTotalPhys ) / k_gigabyte;
        machine->ramUsedPercent = memory.dwMemoryLoad;
    }
}

Detection detectMachine()
{
    Detection machine;
    detectWindows( &machine );
    detectPower( &machine );
    detectProcessor( &machine );
    detectGraphics( &machine );
    detectNetwork( &machine );
    detectSoftware( &machine );
    detectPico( &machine );
    measureLoad( &machine );
    return machine;
}

} // namespace vrchat_performance
