// Keeps Windows.h from defining min() and max()
#ifndef NOMINMAX
#    define NOMINMAX
#endif
#include "elevated_helper_win.h"
#include "perf_text.h"
#include "system_platform.h"
#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QJsonDocument>
#include <QLocalSocket>
#include <QProcess>
#include <QUuid>
#include <Windows.h>
#include <shellapi.h>

namespace vrchat_performance
{
namespace
{
    constexpr int k_startTimeoutMs = 30000;
    constexpr int k_writeTimeoutMs = 30000;
    constexpr int k_restorePointTimeoutMs = 240000;
    // The application keeps the helper only for the time of one operation
    constexpr int k_idleTimeoutMs = 600000;

    // Waits for one complete line.
    bool readLine( QLocalSocket* socket, int timeoutMs, QJsonObject* out )
    {
        QElapsedTimer timer;
        timer.start();
        while ( !socket->canReadLine() )
        {
            const auto left = timeoutMs - static_cast<int>( timer.elapsed() );
            if ( left <= 0 || !socket->waitForReadyRead( left ) )
            {
                return false;
            }
        }
        *out = QJsonDocument::fromJson( socket->readLine() ).object();
        return true;
    }

    void sendLine( QLocalSocket* socket, const QJsonObject& object )
    {
        socket->write( QJsonDocument( object ).toJson( QJsonDocument::Compact )
                       + "\n" );
        while ( socket->bytesToWrite() > 0 && socket->waitForBytesWritten() )
        {
        }
    }
} // namespace

ElevatedHelper::ElevatedHelper() = default;

ElevatedHelper::~ElevatedHelper()
{
    if ( m_socket )
    {
        m_socket->disconnectFromServer();
        delete m_socket;
    }
}

bool ElevatedHelper::start( QString* error )
{
    const auto name = "ovras-vrchat-performance-"
                      + QUuid::createUuid().toString( QUuid::WithoutBraces );
    // An administrator who isn't the signed-in user has to be able to connect
    m_server.setSocketOptions( QLocalServer::WorldAccessOption );
    m_server.setMaxPendingConnections( 1 );
    if ( !m_server.listen( name ) )
    {
        *error = m_server.errorString();
        return false;
    }

    const auto program
        = QDir::toNativeSeparators( QCoreApplication::applicationFilePath() );
    const auto arguments = QString( "%1 %2" ).arg( k_helperArgument, name );
    const auto programW = program.toStdWString();
    const auto argumentsW = arguments.toStdWString();
    SHELLEXECUTEINFOW info = {};
    info.cbSize = sizeof( info );
    info.fMask = SEE_MASK_NOASYNC | SEE_MASK_FLAG_NO_UI;
    info.lpVerb = L"runas";
    info.lpFile = programW.c_str();
    info.lpParameters = argumentsW.c_str();
    info.nShow = SW_HIDE;
    const auto com = CoInitializeEx(
        nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE );
    const bool started = ShellExecuteExW( &info );
    const auto code = GetLastError();
    if ( SUCCEEDED( com ) )
    {
        CoUninitialize();
    }
    if ( !started )
    {
        *error = code == ERROR_CANCELLED
                     ? PerfText::tr( "Administrator rights were refused." )
                     : PerfText::tr( "Windows couldn't start the "
                                     "administrator step (error %1)." )
                           .arg( code );
        return false;
    }
    if ( !m_server.waitForNewConnection( k_startTimeoutMs ) )
    {
        *error = PerfText::tr( "The administrator step didn't answer." );
        return false;
    }
    m_socket = m_server.nextPendingConnection();
    m_server.close();
    return m_socket != nullptr;
}

bool ElevatedHelper::request( const QJsonObject& message,
                              int timeoutMs,
                              QString* error )
{
    if ( !m_socket )
    {
        *error = PerfText::tr( "The administrator step isn't running." );
        return false;
    }
    sendLine( m_socket, message );
    QJsonObject answer;
    if ( !readLine( m_socket, timeoutMs, &answer ) )
    {
        *error = PerfText::tr( "The administrator step didn't answer." );
        return false;
    }
    *error = answer["error"].toString();
    return answer["ok"].toBool();
}

bool ElevatedHelper::write( const Target& target,
                            const QJsonValue& value,
                            QString* error )
{
    return request( { { "op", "write" },
                      { "target", target.toJson() },
                      { "value", value } },
                    k_writeTimeoutMs,
                    error );
}

bool ElevatedHelper::createRestorePoint( QString* error )
{
    return request(
        { { "op", "restore-point" } }, k_restorePointTimeoutMs, error );
}

int runElevatedHelper( const QString& pipeName )
{
    if ( !processIsElevated() )
    {
        return 1;
    }
    QLocalSocket socket;
    socket.connectToServer( pipeName );
    if ( !socket.waitForConnected( 5000 ) )
    {
        return 1;
    }
    SystemPlatform platform;
    QJsonObject message;
    while ( readLine( &socket, k_idleTimeoutMs, &message ) )
    {
        QString error;
        bool ok = false;
        const auto op = message["op"].toString();
        if ( op == "write" )
        {
            Target target;
            const auto value = message["value"];
            if ( Target::fromJson( message["target"].toObject(), &target )
                 && allowedElevated( target, value ) )
            {
                ok = platform.write( target, value, &error );
            }
            else
            {
                error = "Refused: not a setting of this module.";
            }
        }
        else if ( op == "restore-point" )
        {
            ok = createSystemRestorePoint( &error );
        }
        sendLine( &socket, { { "ok", ok }, { "error", error } } );
    }
    return 0;
}

bool processIsElevated()
{
    HANDLE token = nullptr;
    if ( !OpenProcessToken( GetCurrentProcess(), TOKEN_QUERY, &token ) )
    {
        return false;
    }
    TOKEN_ELEVATION elevation = {};
    DWORD size = 0;
    const bool ok = GetTokenInformation(
        token, TokenElevation, &elevation, sizeof( elevation ), &size );
    CloseHandle( token );
    return ok && elevation.TokenIsElevated != 0;
}

bool createSystemRestorePoint( QString* error )
{
    wchar_t system[MAX_PATH] = {};
    GetSystemDirectoryW( system, MAX_PATH );
    const auto powershell = QString::fromWCharArray( system )
                            + "\\WindowsPowerShell\\v1.0\\powershell.exe";
    // Windows silently skips the point when one was made in the last 24 hours,
    // so the newest point is compared before and after.
    const QString script
        = "$ErrorActionPreference='Stop';"
          "$a=(Get-ComputerRestorePoint|Measure-Object SequenceNumber "
          "-Maximum).Maximum;"
          "Checkpoint-Computer -Description 'OVR Advanced Settings: VRChat "
          "PCVR' -RestorePointType MODIFY_SETTINGS "
          "-WarningAction SilentlyContinue;"
          "$b=(Get-ComputerRestorePoint|Measure-Object SequenceNumber "
          "-Maximum).Maximum;"
          "if($a -eq $b){exit 3}";
    QProcess process;
    process.setCreateProcessArgumentsModifier(
        []( QProcess::CreateProcessArguments* args )
        { args->flags |= CREATE_NO_WINDOW; } );
    process.start( powershell,
                   { "-NoProfile", "-NonInteractive", "-Command", script } );
    if ( !process.waitForFinished( k_restorePointTimeoutMs - 10000 ) )
    {
        process.kill();
        process.waitForFinished();
        *error = PerfText::tr( "Windows took too long to create the restore "
                               "point." );
        return false;
    }
    if ( process.exitCode() == 3 )
    {
        *error = PerfText::tr( "Windows already made a restore point in the "
                               "last 24 hours and didn't add another one." );
        return false;
    }
    if ( process.exitStatus() != QProcess::NormalExit
         || process.exitCode() != 0 )
    {
        *error = PerfText::tr( "Windows couldn't create a restore point. "
                               "System Protection may be off for this "
                               "drive." );
        return false;
    }
    return true;
}

} // namespace vrchat_performance
