#pragma once
#include "perf_types.h"
#include <QByteArray>
#include <QLocalServer>
#include <memory>

namespace vrchat_performance
{
constexpr auto k_helperArgument = "--vrchat-performance-helper";

// Second instance of this program running as administrator. It only accepts
// the writes listed in allowedElevated(), answers over a local pipe and exits
// when the pipe closes. Used from one worker thread.
class ElevatedHelper
{
public:
    ElevatedHelper();
    ~ElevatedHelper();
    ElevatedHelper( const ElevatedHelper& ) = delete;
    ElevatedHelper& operator=( const ElevatedHelper& ) = delete;

    bool start( QString* error );
    bool write( const Target& target, const QJsonValue& value, QString* error );
    bool createRestorePoint( QString* error );

private:
    bool request( const QJsonObject& message, int timeoutMs, QString* error );

    QLocalServer m_server;
    QLocalSocket* m_socket = nullptr;
};

// Entry point of the elevated instance.
int runElevatedHelper( const QString& pipeName );

bool processIsElevated();
bool createSystemRestorePoint( QString* error );
} // namespace vrchat_performance
