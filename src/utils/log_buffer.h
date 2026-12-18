#pragma once
#include <QString>
#include <QtLogging>
#include <vector>

// Thread safe ring buffer of the most recent warnings and errors, filled by
// the application's Qt message handler and read by the Diagnostics tab.
namespace log_buffer
{
struct Entry
{
    qint64 msecsSinceEpoch = 0;
    QtMsgType type = QtInfoMsg;
    QString message;
};

constexpr std::size_t k_capacity = 250;

void record( QtMsgType type, const QString& message );
// Oldest first.
[[nodiscard]] std::vector<Entry> snapshot();
[[nodiscard]] int warningCount();
[[nodiscard]] int errorCount();
// Increases on every recorded entry, lets readers skip unchanged buffers.
[[nodiscard]] unsigned long long revision();
void clear();
} // namespace log_buffer
