#include "perf_types.h"
#include "perf_constants.h"
#include <QRegularExpression>
#include <cmath>

namespace vrchat_performance
{
namespace
{
    constexpr const char* k_kindNames[]
        = { "power-scheme", "power-value", "power-active", "registry",
            "nv-profile",   "nv-setting",  "json-file",    "json-key" };
    constexpr int k_kindCount = 8;

    bool isGuid( const QString& text )
    {
        static const QRegularExpression re(
            "^[0-9a-f]{8}(-[0-9a-f]{4}){3}-[0-9a-f]{12}$" );
        return re.match( text ).hasMatch();
    }

    bool isDword( const QJsonValue& value )
    {
        const double d = value.toDouble( -1 );
        return value.isDouble() && d >= 0 && d <= 4294967295.0
               && std::floor( d ) == d;
    }
} // namespace

QString Target::text() const
{
    switch ( kind )
    {
    case Kind::PowerScheme:
        return "powercfg /duplicatescheme " + path;
    case Kind::PowerValue:
        return "powercfg /setacvalueindex " + path + " "
               + QString( name ).replace( '/', ' ' );
    case Kind::PowerActive:
        return "powercfg /setactive";
    case Kind::Registry:
        return path + "\\" + name;
    case Kind::NvProfile:
        return "NVIDIA DRS: vrchat.exe";
    case Kind::NvSetting:
        return "NVIDIA DRS: vrchat.exe " + name;
    case Kind::JsonFile:
        return path;
    case Kind::JsonKey:
        return path + " : " + name;
    }
    return {};
}

QJsonObject Target::toJson() const
{
    return { { "kind", k_kindNames[static_cast<int>( kind )] },
             { "path", path },
             { "name", name } };
}

bool Target::fromJson( const QJsonObject& object, Target* out )
{
    const auto kindName = object["kind"].toString();
    for ( int i = 0; i < k_kindCount; ++i )
    {
        if ( kindName == k_kindNames[i] )
        {
            *out = { static_cast<Kind>( i ),
                     object["path"].toString(),
                     object["name"].toString() };
            return true;
        }
    }
    return false;
}

bool sameValue( const QJsonValue& a, const QJsonValue& b )
{
    if ( a.isDouble() && b.isDouble() )
    {
        // SteamVR stores floats, 1.2 comes back as 1.2000000476837158
        return std::abs( a.toDouble() - b.toDouble() ) < 0.0005;
    }
    return a == b;
}

QString valueText( const QJsonValue& value )
{
    switch ( value.type() )
    {
    case QJsonValue::Null:
        return "(absent)";
    case QJsonValue::Undefined:
        return "(?)";
    case QJsonValue::Bool:
        return value.toBool() ? "true" : "false";
    case QJsonValue::Double:
        return value.toDouble() == std::floor( value.toDouble() )
                   ? QString::number( value.toInteger() )
                   : QString::number( value.toDouble(), 'g', 6 );
    default:
        return value.toString();
    }
}

bool needsElevation( const Target& target )
{
    switch ( target.kind )
    {
    case Kind::PowerScheme:
    case Kind::PowerValue:
    case Kind::PowerActive:
    case Kind::NvProfile:
    case Kind::NvSetting:
        return true;
    case Kind::Registry:
        return target.path.startsWith( "HKLM\\" );
    default:
        return false;
    }
}

bool allowedElevated( const Target& target, const QJsonValue& value )
{
    switch ( target.kind )
    {
    case Kind::PowerScheme:
        // Only our own copy of the plan is ever created or deleted.
        return target.path == k_ownUltimatePlan
               && ( value.isNull() || value == QJsonValue( true ) );
    case Kind::PowerActive:
        return isGuid( value.toString() );
    case Kind::PowerValue:
        for ( const auto& p : k_powerValues )
        {
            if ( target.name == p )
            {
                return isGuid( target.path )
                       && ( value.isNull() || isDword( value ) );
            }
        }
        return false;
    case Kind::Registry:
        for ( const auto& r : k_machineRegistry )
        {
            if ( target.path == r.path && target.name == r.name )
            {
                return value.isNull() || isDword( value );
            }
        }
        return false;
    case Kind::NvProfile:
        return value.isNull() || value == QJsonValue( true )
               || value == QJsonValue( k_nvProfileOnly );
    case Kind::NvSetting:
        for ( const auto& id : k_nvWritable )
        {
            if ( target.name == id )
            {
                return value.isNull() || isDword( value );
            }
        }
        return false;
    default:
        return false;
    }
}

} // namespace vrchat_performance
