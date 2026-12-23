#pragma once

#include <QDebug>
#include <cmath>
#include <cstddef>
#include <openvr.h>
#include <string>
#include <vector>
#include "../settings/settings_object.h"

namespace advsettings
{
struct ChaperoneProfile : settings::ISettingsObject
{
    std::string profileName;

    bool includesChaperoneGeometry = false;
    // Upper bound on saved chaperone quads, This is an insane amount mainly
    // just exists to trigger a sanity check
    static constexpr std::size_t k_maxChaperoneQuads = 32768;

    std::vector<vr::HmdQuad_t> chaperoneGeometryQuads;
    vr::HmdMatrix34_t standingCenter
        = { { { 1, 0, 0, 0 }, { 0, 1, 0, 0 }, { 0, 0, 1, 0 } } };
    float playSpaceAreaX = 0.0f;
    float playSpaceAreaZ = 0.0f;
    bool includesVisibility = false;
    float visibility = 0.6f;

    bool includesFadeDistance = false;
    float fadeDistance = 0.7f;

    bool includesCenterMarker = false;
    bool centerMarker = false;

    bool includesPlaySpaceMarker = false;
    bool playSpaceMarker = false;

    bool includesFloorBoundsMarker = false;
    bool floorBoundsMarker = false;

    bool includesBoundsColor = false;
    int boundsColor[3] = { 0, 0, 0 };

    bool includesChaperoneStyle = false;
    int chaperoneStyle = 0;

    bool includesForceBounds = false;
    bool forceBounds = false;

    bool includesProximityWarningSettings = false;
    bool enableChaperoneSwitchToBeginner = false;
    float chaperoneSwitchToBeginnerDistance = 0.0f;
    bool enableChaperoneHapticFeedback = false;
    float chaperoneHapticFeedbackDistance = 0.0f;
    bool enableChaperoneAlarmSound = false;
    bool chaperoneAlarmSoundLooping = true;
    bool chaperoneAlarmSoundAdjustVolume = false;
    float chaperoneAlarmSoundDistance = 0.0f;
    bool enableChaperoneShowDashboard = false;
    float chaperoneShowDashboardDistance = 0.0f;
    bool centerMarkerNew = false;
    float chaperoneDimHeight = 0.0f;

    // False when committing the geometry would leave SteamVR with a broken
    // room: no wall with a length, values that aren't numbers, or a standing
    // pose that isn't a rotation.
    bool hasUsableGeometry() const
    {
        bool anyWallHasLength = false;
        for ( const auto& quad : chaperoneGeometryQuads )
        {
            for ( const auto& corner : quad.vCorners )
            {
                for ( const auto& value : corner.v )
                {
                    if ( !std::isfinite( value ) )
                    {
                        return false;
                    }
                }
            }
            const auto& from = quad.vCorners[0].v;
            const auto& to = quad.vCorners[3].v;
            if ( std::hypot( to[0] - from[0], to[2] - from[2] ) > 0.001f )
            {
                anyWallHasLength = true;
            }
        }
        if ( !anyWallHasLength )
        {
            return false;
        }

        constexpr float k_tolerance = 0.05f;
        const auto& m = standingCenter.m;
        for ( int a = 0; a < 3; ++a )
        {
            if ( !std::isfinite( m[a][3] ) )
            {
                return false;
            }
            for ( int b = a; b < 3; ++b )
            {
                const float dot
                    = m[a][0] * m[b][0] + m[a][1] * m[b][1] + m[a][2] * m[b][2];
                const float expected = ( a == b ) ? 1.0f : 0.0f;
                // Written so that NaN is refused too
                if ( !( std::fabs( dot - expected ) <= k_tolerance ) )
                {
                    return false;
                }
            }
        }

        return std::isfinite( playSpaceAreaX )
               && std::isfinite( playSpaceAreaZ ) && playSpaceAreaX >= 0.0f
               && playSpaceAreaZ >= 0.0f;
    }

    virtual settings::SettingsObjectData saveSettings() const override
    {
        settings::SettingsObjectData o;

        o.addValue( profileName );

        o.addValue( includesChaperoneGeometry );
        o.addValue( static_cast<int>( chaperoneGeometryQuads.size() ) );

        const auto chaperoneGeometryQuadsValid
            = !chaperoneGeometryQuads.empty();
        o.addValue( chaperoneGeometryQuadsValid );

        if ( chaperoneGeometryQuadsValid )
        {
            for ( auto& arrayMember : chaperoneGeometryQuads )
            {
                for ( auto& corner : arrayMember.vCorners )
                {
                    for ( auto& vector : corner.v )
                    {
                        o.addValue( static_cast<double>( vector ) );
                    }
                }
            }
        }

        for ( int i = 0; i < 3; ++i )
        {
            for ( int j = 0; j < 4; ++j )
            {
                o.addValue( static_cast<double>( standingCenter.m[i][j] ) );
            }
        }

        o.addValue( static_cast<double>( playSpaceAreaX ) );
        o.addValue( static_cast<double>( playSpaceAreaZ ) );

        o.addValue( includesVisibility );
        o.addValue( static_cast<double>( visibility ) );

        o.addValue( includesFadeDistance );
        o.addValue( static_cast<double>( fadeDistance ) );

        o.addValue( includesCenterMarker );
        o.addValue( centerMarker );

        o.addValue( includesPlaySpaceMarker );
        o.addValue( playSpaceMarker );

        o.addValue( includesFloorBoundsMarker );
        o.addValue( floorBoundsMarker );

        o.addValue( includesBoundsColor );

        for ( const auto& c : boundsColor )
        {
            o.addValue( c );
        }

        o.addValue( includesChaperoneStyle );
        o.addValue( chaperoneStyle );

        o.addValue( includesForceBounds );
        o.addValue( forceBounds );

        o.addValue( includesProximityWarningSettings );
        o.addValue( enableChaperoneSwitchToBeginner );
        o.addValue( static_cast<double>( chaperoneSwitchToBeginnerDistance ) );
        o.addValue( enableChaperoneHapticFeedback );
        o.addValue( static_cast<double>( chaperoneHapticFeedbackDistance ) );
        o.addValue( enableChaperoneAlarmSound );
        o.addValue( chaperoneAlarmSoundLooping );
        o.addValue( chaperoneAlarmSoundAdjustVolume );
        o.addValue( static_cast<double>( chaperoneAlarmSoundDistance ) );
        o.addValue( enableChaperoneShowDashboard );
        o.addValue( static_cast<double>( chaperoneShowDashboardDistance ) );
        o.addValue( centerMarkerNew );
        o.addValue( static_cast<double>( chaperoneDimHeight ) );

        return o;
    }

    virtual void loadSettings( settings::SettingsObjectData& obj ) override
    {
        profileName = obj.getNextValueOrDefault( "" );

        includesChaperoneGeometry = obj.getNextValueOrDefault( false );
        const int savedQuadCount = obj.getNextValueOrDefault( 0 );

        const auto chaperoneGeometryQuadsValid
            = obj.getNextValueOrDefault( false );

        chaperoneGeometryQuads.clear();

        //basic check against data corruption
        if ( chaperoneGeometryQuadsValid )
        {
            constexpr std::size_t k_doublesPerQuad = 4 * 3;
            // Standing pose, play area, visibility, fade distance, four
            // proximity distances and the dim height
            constexpr std::size_t k_doublesAfterQuads = 12 + 2 + 1 + 1 + 4 + 1;
            const auto quadsAvailable
                = obj.remainingValuesOfType<double>() / k_doublesPerQuad;

            if ( savedQuadCount > 0
                 && static_cast<std::size_t>( savedQuadCount )
                        <= k_maxChaperoneQuads
                 && static_cast<std::size_t>( savedQuadCount )
                        <= quadsAvailable )
            {
                chaperoneGeometryQuads.resize(
                    static_cast<std::size_t>( savedQuadCount ) );

                for ( auto& arrayMember : chaperoneGeometryQuads )
                {
                    for ( auto& corner : arrayMember.vCorners )
                    {
                        for ( auto& vector : corner.v )
                        {
                            vector = static_cast<float>(
                                obj.getNextValueOrDefault( 0.0 ) );
                        }
                    }
                }

                // Up to 2.1.0, saving over an existing profile appended the
                // old walls to the new ones without counting them. Skip them,
                // or everything below is read from the wrong place.
                const auto remaining = obj.remainingValuesOfType<double>();
                if ( remaining > k_doublesAfterQuads )
                {
                    const auto extra = remaining - k_doublesAfterQuads;
                    // One value less in profiles older than the dim height
                    const auto toSkip
                        = ( extra + 1 ) / k_doublesPerQuad * k_doublesPerQuad;
                    if ( extra + 1 - toSkip <= 1 )
                    {
                        qWarning() << "Chaperone profile" << profileName.c_str()
                                   << "holds" << toSkip / k_doublesPerQuad
                                   << "walls of an older save; ignoring them.";
                        for ( std::size_t i = 0; i < toSkip; ++i )
                        {
                            obj.getNextValueOrDefault( 0.0 );
                        }
                    }
                }
            }
            else
            {
                qWarning() << "Chaperone profile" << profileName.c_str()
                           << "has invalid geometry: saved quad count"
                           << savedQuadCount << "(max" << k_maxChaperoneQuads
                           << ", data for" << quadsAvailable
                           << "). Geometry will be ignored.";
            }
        }

        if ( includesChaperoneGeometry && chaperoneGeometryQuads.empty() )
        {
            qWarning() << "Chaperone profile" << profileName.c_str()
                       << "has no usable geometry; disabling geometry for it.";
            includesChaperoneGeometry = false;
        }

        for ( int i = 0; i < 3; ++i )
        {
            for ( int j = 0; j < 4; ++j )
            {
                standingCenter.m[i][j]
                    = static_cast<float>( obj.getNextValueOrDefault( 0.0 ) );
            }
        }

        playSpaceAreaX = static_cast<float>( obj.getNextValueOrDefault( 0.0 ) );
        playSpaceAreaZ = static_cast<float>( obj.getNextValueOrDefault( 0.0 ) );

        includesVisibility = obj.getNextValueOrDefault( false );
        visibility = static_cast<float>( obj.getNextValueOrDefault( 0.6 ) );

        includesFadeDistance = obj.getNextValueOrDefault( false );
        fadeDistance = static_cast<float>( obj.getNextValueOrDefault( 0.7 ) );

        includesCenterMarker = obj.getNextValueOrDefault( false );
        centerMarker = obj.getNextValueOrDefault( false );

        includesPlaySpaceMarker = obj.getNextValueOrDefault( false );
        playSpaceMarker = obj.getNextValueOrDefault( false );

        includesFloorBoundsMarker = obj.getNextValueOrDefault( false );
        floorBoundsMarker = obj.getNextValueOrDefault( false );

        includesBoundsColor = obj.getNextValueOrDefault( false );

        for ( auto& c : boundsColor )
        {
            c = obj.getNextValueOrDefault( 0 );
        }

        includesChaperoneStyle = obj.getNextValueOrDefault( false );
        chaperoneStyle = obj.getNextValueOrDefault( 0 );

        includesForceBounds = obj.getNextValueOrDefault( false );
        forceBounds = obj.getNextValueOrDefault( false );

        includesProximityWarningSettings = obj.getNextValueOrDefault( false );
        enableChaperoneSwitchToBeginner = obj.getNextValueOrDefault( false );
        chaperoneSwitchToBeginnerDistance
            = static_cast<float>( obj.getNextValueOrDefault( 0.0 ) );
        enableChaperoneHapticFeedback = obj.getNextValueOrDefault( false );
        chaperoneHapticFeedbackDistance
            = static_cast<float>( obj.getNextValueOrDefault( 0.0 ) );
        enableChaperoneAlarmSound = obj.getNextValueOrDefault( false );
        chaperoneAlarmSoundLooping = obj.getNextValueOrDefault( true );
        chaperoneAlarmSoundAdjustVolume = obj.getNextValueOrDefault( false );
        chaperoneAlarmSoundDistance
            = static_cast<float>( obj.getNextValueOrDefault( 0.0 ) );
        enableChaperoneShowDashboard = obj.getNextValueOrDefault( false );
        chaperoneShowDashboardDistance
            = static_cast<float>( obj.getNextValueOrDefault( 0.0 ) );
        centerMarkerNew = obj.getNextValueOrDefault( false );
        chaperoneDimHeight
            = static_cast<float>( obj.getNextValueOrDefault( 0.0 ) );
    }

    virtual std::string settingsName() const override
    {
        return "ChaperoneTabController::ChaperoneProfile";
    }
};

} // namespace advsettings
