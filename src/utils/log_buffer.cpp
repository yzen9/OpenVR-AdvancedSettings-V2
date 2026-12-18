#include "log_buffer.h"
#include <QDateTime>
#include <deque>
#include <mutex>

namespace log_buffer
{
namespace
{
    std::mutex g_mutex;
    std::deque<Entry> g_entries;
    int g_warnings = 0;
    int g_errors = 0;
    unsigned long long g_revision = 0;
} // namespace

void record( QtMsgType type, const QString& message )
{
    // Only problems are kept, informational logging stays in the log file.
    if ( type != QtWarningMsg && type != QtCriticalMsg && type != QtFatalMsg )
    {
        return;
    }
    const auto now = QDateTime::currentMSecsSinceEpoch();
    std::lock_guard<std::mutex> lock( g_mutex );
    g_entries.push_back( Entry{ now, type, message } );
    while ( g_entries.size() > k_capacity )
    {
        g_entries.pop_front();
    }
    if ( type == QtWarningMsg )
    {
        ++g_warnings;
    }
    else
    {
        ++g_errors;
    }
    ++g_revision;
}

std::vector<Entry> snapshot()
{
    std::lock_guard<std::mutex> lock( g_mutex );
    return { g_entries.begin(), g_entries.end() };
}

int warningCount()
{
    std::lock_guard<std::mutex> lock( g_mutex );
    return g_warnings;
}

int errorCount()
{
    std::lock_guard<std::mutex> lock( g_mutex );
    return g_errors;
}

unsigned long long revision()
{
    std::lock_guard<std::mutex> lock( g_mutex );
    return g_revision;
}

void clear()
{
    std::lock_guard<std::mutex> lock( g_mutex );
    g_entries.clear();
    g_warnings = 0;
    g_errors = 0;
    ++g_revision;
}
} // namespace log_buffer
