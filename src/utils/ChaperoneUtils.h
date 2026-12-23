#pragma once

#include <memory>
#include <mutex>
#include <openvr.h>
#include <cmath>
#include <vector>
#include <algorithm>

namespace utils
{
struct ChaperoneQuadData
{
    float distance;
    vr::HmdVector3_t nearestPoint;
    vr::HmdVector3_t corners[2];

    const vr::HmdVector3_t& closestCorner( const vr::HmdVector3_t& point ) const
    {
        auto cornerDistanceA = std::pow( point.v[0] - corners[0].v[0], 2.0 )
                               + std::pow( point.v[2] - corners[0].v[2], 2.0 );
        auto cornerDistanceB = std::pow( point.v[0] - corners[1].v[0], 2.0 )
                               + std::pow( point.v[2] - corners[1].v[2], 2.0 );
        return ( cornerDistanceA < cornerDistanceB ) ? corners[0] : corners[1];
    }
};

// The wall closest to the point the distances were computed for. Walls without
// length have no distance and are ignored; the distance is NaN when no wall has
// one.
inline ChaperoneQuadData
    nearestQuad( const std::vector<ChaperoneQuadData>& distances )
{
    ChaperoneQuadData nearest{};
    nearest.distance = NAN;
    for ( const auto& quad : distances )
    {
        if ( !std::isnan( quad.distance )
             && ( std::isnan( nearest.distance )
                  || quad.distance < nearest.distance ) )
        {
            nearest = quad;
        }
    }
    return nearest;
}

class ChaperoneUtils
{
private:
    std::recursive_mutex _mutex;
    uint32_t _quadsCount = 0;
    std::vector<vr::HmdVector3_t> _corners;
    bool _chaperoneWellFormed = true;
    std::vector<ChaperoneQuadData>
        _getDistancesToChaperone( const vr::HmdVector3_t& point );

public:
    const vr::HmdVector3_t& getCorner( size_t i ) const noexcept
    {
        return _corners[i];
    }
    uint32_t quadsCount() const noexcept
    {
        return _quadsCount;
    }
    bool isChaperoneWellFormed() const noexcept
    {
        return _chaperoneWellFormed;
    }

    std::recursive_mutex& mutex() noexcept
    {
        return _mutex;
    }

    void loadChaperoneData( bool fromLiveBounds = true );

    std::vector<ChaperoneQuadData>
        getDistancesToChaperone( const vr::HmdVector3_t& point,
                                 bool doLock = false )
    {
        if ( doLock )
        {
            std::lock_guard<std::recursive_mutex> lock( _mutex );
            return _getDistancesToChaperone( point );
        }
        else
        {
            return _getDistancesToChaperone( point );
        }
    }

    ChaperoneQuadData getDistanceToChaperone( const vr::HmdVector3_t& point,
                                              bool doLock = false )
    {
        return nearestQuad( getDistancesToChaperone( point, doLock ) );
    }
};

} // end namespace utils
