#pragma once

#include <QDateTime>

namespace alarm_clock
{
// True when the alarm time was reached after the previous check, up to and
// including now. Works across midnight and however far apart the checks are.
[[nodiscard]] inline bool alarmDue( const QDateTime& previousCheck,
                                    const QDateTime& now,
                                    const QTime& alarm )
{
    // First check, or the clock was set back
    if ( !previousCheck.isValid() || now <= previousCheck )
    {
        return false;
    }
    for ( const auto& day : { previousCheck.date(), now.date() } )
    {
        const QDateTime due( day, alarm );
        if ( due > previousCheck && due <= now )
        {
            return true;
        }
    }
    return false;
}

} // namespace alarm_clock
