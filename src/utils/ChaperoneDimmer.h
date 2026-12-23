#pragma once

#include <algorithm>
#include <chrono>
#include <optional>

namespace utils
{
// Fades the chaperone out while the headset is below the dim height, and
// remembers the fade distance the user chose so that it can be put back.
class ChaperoneDimmer
{
public:
    using Clock = std::chrono::steady_clock;

    // Call with every valid headset pose. Returns the fade distance to put
    // back when dimming ends.
    std::optional<float> updateHeadHeight( float headHeight,
                                           float dimHeight,
                                           float currentFadeDistance,
                                           Clock::time_point now )
    {
        const bool below = dimHeight > 0.0f && headHeight < dimHeight;
        if ( below && !m_active )
        {
            m_active = true;
            m_fadeStart = now;
            m_userFadeDistance = currentFadeDistance;
        }
        else if ( !below )
        {
            return stop();
        }
        return {};
    }

    // The dimmed fade distance to apply now, nothing once it has reached 0.
    std::optional<float> fade( Clock::time_point now )
    {
        if ( !m_active || !m_fadeStart )
        {
            return {};
        }
        // Unchanged for five seconds, then down to 0 in five more.
        const auto elapsed
            = std::chrono::duration<float>( now - *m_fadeStart ).count();
        if ( elapsed > 10.0f )
        {
            m_fadeStart.reset();
            return 0.0f;
        }
        return std::clamp( 2.0f - elapsed / 5.0f, 0.0f, 1.0f )
               * m_userFadeDistance;
    }

    // Ends dimming. Returns the fade distance to put back, if it was active.
    std::optional<float> stop()
    {
        if ( !m_active )
        {
            return {};
        }
        m_active = false;
        m_fadeStart.reset();
        return m_userFadeDistance;
    }

    bool isActive() const noexcept
    {
        return m_active;
    }

    float userFadeDistance() const noexcept
    {
        return m_userFadeDistance;
    }

    void setUserFadeDistance( float value ) noexcept
    {
        m_userFadeDistance = value;
    }

private:
    bool m_active = false;
    float m_userFadeDistance = 0.0f;
    std::optional<Clock::time_point> m_fadeStart;
};

} // end namespace utils
