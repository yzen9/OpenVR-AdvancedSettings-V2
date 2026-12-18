#include "ThemeController.h"
#include <QtLogging>
#include <QtDebug>
#include <algorithm>
#include <cmath>
#include "../settings/settings.h"

// application namespace
namespace advsettings
{
namespace
{
    constexpr int k_themeModeCount = 3;
    constexpr int k_surfaceTintCount = 3;
    constexpr int k_cardStyleCount = 3;
    constexpr int k_densityCount = 3;
    constexpr int k_indicatorStyleCount = 2;
    constexpr auto k_defaultAccent = "#3b8eea";

    QColor mixColors( const QColor& a, const QColor& b, double t )
    {
        const float ft = static_cast<float>( std::clamp( t, 0.0, 1.0 ) );
        auto lerp = [ft]( float x, float y ) { return x + ( y - x ) * ft; };
        return QColor::fromRgbF( lerp( a.redF(), b.redF() ),
                                 lerp( a.greenF(), b.greenF() ),
                                 lerp( a.blueF(), b.blueF() ),
                                 lerp( a.alphaF(), b.alphaF() ) );
    }

    // Relative luminance (sRGB approximation), used to pick text on accent.
    double luminance( const QColor& c )
    {
        return 0.2126 * static_cast<double>( c.redF() )
               + 0.7152 * static_cast<double>( c.greenF() )
               + 0.0722 * static_cast<double>( c.blueF() );
    }

    // 0 graphite (cool grey), 1 slate (blue grey). 2 is neutral grey and
    // has no tint colour, see rebuildPalette().
    QColor tintColor( int tint )
    {
        return tint == 1 ? QColor( "#3a6fd8" ) : QColor( "#5b7290" );
    }
} // namespace

void ThemeController::initStage1()
{
    m_accent = parseAccent( QString::fromStdString( settings::getSetting(
        settings::StringSetting::INTERFACE_accentColor ) ) );
    rebuildPalette();
}

void ThemeController::setOverlayHandle( vr::VROverlayHandle_t handle )
{
    m_overlayHandle = handle;
    applyOverlayProperties();
    emit overlayControlsAvailableChanged( overlayControlsAvailable() );
}

QColor ThemeController::parseAccent( const QString& name )
{
    QColor c( name.trimmed() );
    if ( !c.isValid() )
    {
        return QColor( k_defaultAccent );
    }
    c.setAlpha( 255 );
    return c;
}

double ThemeController::clampDouble( double value, double min, double max )
{
    if ( std::isnan( value ) )
    {
        return min;
    }
    return std::clamp( value, min, max );
}

int ThemeController::clampInt( int value, int min, int max )
{
    return std::clamp( value, min, max );
}

// ---------------------------------------------------------------- settings

int ThemeController::themeMode() const
{
    return clampInt(
        settings::getSetting( settings::IntSetting::INTERFACE_themeMode ),
        0,
        k_themeModeCount - 1 );
}

int ThemeController::surfaceTint() const
{
    return clampInt(
        settings::getSetting( settings::IntSetting::INTERFACE_surfaceTint ),
        0,
        k_surfaceTintCount - 1 );
}

QString ThemeController::accentColorName() const
{
    return m_accent.name();
}

int ThemeController::cardStyle() const
{
    return clampInt(
        settings::getSetting( settings::IntSetting::INTERFACE_cardStyle ),
        0,
        k_cardStyleCount - 1 );
}

int ThemeController::density() const
{
    return clampInt(
        settings::getSetting( settings::IntSetting::INTERFACE_density ),
        0,
        k_densityCount - 1 );
}

int ThemeController::indicatorStyle() const
{
    return clampInt(
        settings::getSetting( settings::IntSetting::INTERFACE_indicatorStyle ),
        0,
        k_indicatorStyleCount - 1 );
}

double ThemeController::cornerRadius() const
{
    return clampDouble(
        settings::getSetting( settings::DoubleSetting::INTERFACE_cornerRadius ),
        k_minCornerRadius,
        k_maxCornerRadius );
}

double ThemeController::textScale() const
{
    return clampDouble(
        settings::getSetting( settings::DoubleSetting::INTERFACE_textScale ),
        k_minTextScale,
        k_maxTextScale );
}

double ThemeController::elementScale() const
{
    return clampDouble(
        settings::getSetting( settings::DoubleSetting::INTERFACE_elementScale ),
        k_minElementScale,
        k_maxElementScale );
}

bool ThemeController::animationsEnabled() const
{
    return settings::getSetting(
        settings::BoolSetting::INTERFACE_animationsEnabled );
}

double ThemeController::overlayWidth() const
{
    return clampDouble(
        settings::getSetting( settings::DoubleSetting::INTERFACE_overlayWidth ),
        k_minOverlayWidth,
        k_maxOverlayWidth );
}

double ThemeController::overlayAlpha() const
{
    return clampDouble(
        settings::getSetting( settings::DoubleSetting::INTERFACE_overlayAlpha ),
        k_minOverlayAlpha,
        k_maxOverlayAlpha );
}

bool ThemeController::overlayControlsAvailable() const
{
    return m_overlayHandle != vr::k_ulOverlayHandleInvalid;
}

void ThemeController::setThemeMode( int value, bool notify )
{
    value = clampInt( value, 0, k_themeModeCount - 1 );
    if ( value == themeMode() )
    {
        return;
    }
    settings::setSetting( settings::IntSetting::INTERFACE_themeMode, value );
    rebuildPalette();
    if ( notify )
    {
        emit themeModeChanged( value );
    }
}

void ThemeController::setSurfaceTint( int value, bool notify )
{
    value = clampInt( value, 0, k_surfaceTintCount - 1 );
    if ( value == surfaceTint() )
    {
        return;
    }
    settings::setSetting( settings::IntSetting::INTERFACE_surfaceTint, value );
    rebuildPalette();
    if ( notify )
    {
        emit surfaceTintChanged( value );
    }
}

void ThemeController::setAccentColorName( QString value, bool notify )
{
    const auto c = parseAccent( value );
    if ( c == m_accent )
    {
        return;
    }
    m_accent = c;
    settings::setSetting( settings::StringSetting::INTERFACE_accentColor,
                          c.name().toStdString() );
    rebuildPalette();
    if ( notify )
    {
        emit accentColorNameChanged( c.name() );
    }
}

void ThemeController::setCardStyle( int value, bool notify )
{
    value = clampInt( value, 0, k_cardStyleCount - 1 );
    if ( value == cardStyle() )
    {
        return;
    }
    settings::setSetting( settings::IntSetting::INTERFACE_cardStyle, value );
    rebuildPalette();
    if ( notify )
    {
        emit cardStyleChanged( value );
    }
}

void ThemeController::setDensity( int value, bool notify )
{
    value = clampInt( value, 0, k_densityCount - 1 );
    if ( value == density() )
    {
        return;
    }
    settings::setSetting( settings::IntSetting::INTERFACE_density, value );
    emit metricsChanged();
    if ( notify )
    {
        emit densityChanged( value );
    }
}

void ThemeController::setIndicatorStyle( int value, bool notify )
{
    value = clampInt( value, 0, k_indicatorStyleCount - 1 );
    if ( value == indicatorStyle() )
    {
        return;
    }
    settings::setSetting( settings::IntSetting::INTERFACE_indicatorStyle,
                          value );
    if ( notify )
    {
        emit indicatorStyleChanged( value );
    }
}

void ThemeController::setCornerRadius( double value, bool notify )
{
    value = std::round(
        clampDouble( value, k_minCornerRadius, k_maxCornerRadius ) );
    if ( value == cornerRadius() )
    {
        return;
    }
    settings::setSetting( settings::DoubleSetting::INTERFACE_cornerRadius,
                          value );
    emit metricsChanged();
    if ( notify )
    {
        emit cornerRadiusChanged( value );
    }
}

void ThemeController::setTextScale( double value, bool notify )
{
    value = clampDouble( value, k_minTextScale, k_maxTextScale );
    if ( std::abs( value - textScale() ) < 0.001 )
    {
        return;
    }
    settings::setSetting( settings::DoubleSetting::INTERFACE_textScale, value );
    emit metricsChanged();
    if ( notify )
    {
        emit textScaleChanged( value );
    }
}

void ThemeController::setElementScale( double value, bool notify )
{
    value = clampDouble( value, k_minElementScale, k_maxElementScale );
    if ( std::abs( value - elementScale() ) < 0.001 )
    {
        return;
    }
    settings::setSetting( settings::DoubleSetting::INTERFACE_elementScale,
                          value );
    emit metricsChanged();
    if ( notify )
    {
        emit elementScaleChanged( value );
    }
}

void ThemeController::setAnimationsEnabled( bool value, bool notify )
{
    if ( value == animationsEnabled() )
    {
        return;
    }
    settings::setSetting( settings::BoolSetting::INTERFACE_animationsEnabled,
                          value );
    emit metricsChanged();
    if ( notify )
    {
        emit animationsEnabledChanged( value );
    }
}

void ThemeController::setOverlayWidth( double value, bool notify )
{
    value = clampDouble( value, k_minOverlayWidth, k_maxOverlayWidth );
    if ( std::abs( value - overlayWidth() ) < 0.001 )
    {
        return;
    }
    settings::setSetting( settings::DoubleSetting::INTERFACE_overlayWidth,
                          value );
    applyOverlayProperties();
    if ( notify )
    {
        emit overlayWidthChanged( value );
    }
}

void ThemeController::setOverlayAlpha( double value, bool notify )
{
    value = clampDouble( value, k_minOverlayAlpha, k_maxOverlayAlpha );
    if ( std::abs( value - overlayAlpha() ) < 0.001 )
    {
        return;
    }
    settings::setSetting( settings::DoubleSetting::INTERFACE_overlayAlpha,
                          value );
    applyOverlayProperties();
    if ( notify )
    {
        emit overlayAlphaChanged( value );
    }
}

bool ThemeController::notificationsEnabled() const
{
    return settings::getSetting(
        settings::BoolSetting::INTERFACE_notificationsEnabled );
}

void ThemeController::setNotificationsEnabled( bool value, bool notify )
{
    if ( value == notificationsEnabled() )
    {
        return;
    }
    settings::setSetting( settings::BoolSetting::INTERFACE_notificationsEnabled,
                          value );
    if ( notify )
    {
        emit notificationsEnabledChanged( value );
    }
}

void ThemeController::resetAppearance()
{
    setThemeMode( Dark );
    setSurfaceTint( 0 );
    setAccentColorName( k_defaultAccent );
    setCardStyle( Elevated );
    setDensity( Comfortable );
    setIndicatorStyle( 0 );
    setCornerRadius( 14.0 );
    setTextScale( 1.0 );
    setElementScale( 1.0 );
    setAnimationsEnabled( true );
    setOverlayWidth( 2.8 );
    setOverlayAlpha( 1.0 );
}

void ThemeController::applyOverlayProperties()
{
    if ( m_overlayHandle == vr::k_ulOverlayHandleInvalid || !vr::VROverlay() )
    {
        return;
    }
    auto error = vr::VROverlay()->SetOverlayWidthInMeters(
        m_overlayHandle, static_cast<float>( overlayWidth() ) );
    if ( error != vr::VROverlayError_None )
    {
        qWarning() << "Could not set overlay width:"
                   << vr::VROverlay()->GetOverlayErrorNameFromEnum( error );
    }
    error = vr::VROverlay()->SetOverlayAlpha(
        m_overlayHandle, static_cast<float>( overlayAlpha() ) );
    if ( error != vr::VROverlayError_None )
    {
        qWarning() << "Could not set overlay alpha:"
                   << vr::VROverlay()->GetOverlayErrorNameFromEnum( error );
    }
}

// ------------------------------------------------------------------ palette

void ThemeController::rebuildPalette()
{
    Palette p;
    const auto mode = themeMode();
    if ( mode == Light )
    {
        p.background = QColor( "#e9edf3" );
        p.surface = QColor( "#f7f9fc" );
        p.surfaceAlt = QColor( "#eef1f6" );
        p.card = QColor( "#ffffff" );
        p.cardRaised = QColor( "#f5f7fb" );
        p.cardBorder = QColor( "#d8dee8" );
        p.control = QColor( "#e4e8ef" );
        p.controlHover = QColor( "#d6dce6" );
        p.controlPressed = QColor( "#c8d0dc" );
        p.track = QColor( "#cfd6e1" );
        p.divider = QColor( "#e3e8ef" );
        p.hover = QColor( "#e8ecf3" );
        p.textStrong = QColor( "#0b1018" );
        p.text = QColor( "#1c2430" );
        p.textSecondary = QColor( "#465265" );
        p.textMuted = QColor( "#6b778a" );
        p.textDisabled = QColor( "#a6afbd" );
        p.icon = QColor( "#2a3444" );
        p.success = QColor( "#0f9f6e" );
        p.warning = QColor( "#c47f00" );
        p.danger = QColor( "#d9363e" );
        p.shadow = QColor( 0, 0, 0, 0 );
    }
    else if ( mode == Amoled )
    {
        p.background = QColor( "#000000" );
        p.surface = QColor( "#050608" );
        p.surfaceAlt = QColor( "#0a0c0f" );
        p.card = QColor( "#0c0e12" );
        p.cardRaised = QColor( "#13161b" );
        p.cardBorder = QColor( "#1d2128" );
        p.control = QColor( "#191d24" );
        p.controlHover = QColor( "#232831" );
        p.controlPressed = QColor( "#2c323d" );
        p.track = QColor( "#262b34" );
        p.divider = QColor( "#16191e" );
        p.hover = QColor( "#14171c" );
        p.textStrong = QColor( "#ffffff" );
        p.text = QColor( "#e4e7ec" );
        p.textSecondary = QColor( "#a9b0bc" );
        p.textMuted = QColor( "#79828f" );
        p.textDisabled = QColor( "#444b55" );
        p.icon = QColor( "#e4e7ec" );
        p.success = QColor( "#34d399" );
        p.warning = QColor( "#fbbf24" );
        p.danger = QColor( "#f87171" );
        p.shadow = QColor( 0, 0, 0, 0 );
    }
    else
    {
        p.background = QColor( "#0e1014" );
        p.surface = QColor( "#13161b" );
        p.surfaceAlt = QColor( "#181c22" );
        p.card = QColor( "#191d24" );
        p.cardRaised = QColor( "#20252d" );
        p.cardBorder = QColor( "#282e38" );
        p.control = QColor( "#272d37" );
        p.controlHover = QColor( "#313845" );
        p.controlPressed = QColor( "#3a4351" );
        p.track = QColor( "#323a46" );
        p.divider = QColor( "#232831" );
        p.hover = QColor( "#1f242c" );
        p.textStrong = QColor( "#ffffff" );
        p.text = QColor( "#e3e7ee" );
        p.textSecondary = QColor( "#a8b0bd" );
        p.textMuted = QColor( "#7a8494" );
        p.textDisabled = QColor( "#4b535f" );
        p.icon = QColor( "#dfe4ec" );
        p.success = QColor( "#34d399" );
        p.warning = QColor( "#fbbf24" );
        p.danger = QColor( "#f87171" );
        p.shadow = QColor( 0, 0, 0, 0 );
    }

    // Surface tint: a subtle hue shift of the neutral surfaces.
    const auto tint = tintColor( surfaceTint() );
    const double tintAmount = mode == Light    ? 0.03
                              : mode == Amoled ? 0.035
                                               : 0.045;
    if ( surfaceTint() != 2 )
    {
        for ( QColor* c : { &p.background,
                            &p.surface,
                            &p.surfaceAlt,
                            &p.card,
                            &p.cardRaised,
                            &p.cardBorder,
                            &p.control,
                            &p.controlHover,
                            &p.controlPressed,
                            &p.track,
                            &p.divider,
                            &p.hover } )
        {
            *c = mixColors( *c, tint, tintAmount );
        }
    }
    else
    {
        // Neutral: strip the default cool cast for a true grey.
        for ( QColor* c : { &p.background,
                            &p.surface,
                            &p.surfaceAlt,
                            &p.card,
                            &p.cardRaised,
                            &p.cardBorder,
                            &p.control,
                            &p.controlHover,
                            &p.controlPressed,
                            &p.track,
                            &p.divider,
                            &p.hover } )
        {
            const int grey = qGray( c->rgb() );
            *c = QColor( grey, grey, grey );
        }
    }

    // Panel styles. Raised (default): a lighter surface with a hairline
    // border. Outlined: page coloured panels, the border does the work.
    // Flat: lighter surface, no border.
    if ( cardStyle() == Flat )
    {
        p.cardBorder = QColor( 0, 0, 0, 0 );
    }
    else if ( cardStyle() == Outlined )
    {
        p.card = mixColors( p.background, p.card, 0.25 );
        p.cardBorder = mixColors( p.cardBorder, p.textMuted, 0.2 );
    }

    m_palette = p;
    emit paletteChanged();
}

QColor ThemeController::background() const
{
    return m_palette.background;
}
QColor ThemeController::surface() const
{
    return m_palette.surface;
}
QColor ThemeController::surfaceAlt() const
{
    return m_palette.surfaceAlt;
}
QColor ThemeController::card() const
{
    return m_palette.card;
}
QColor ThemeController::cardRaised() const
{
    return m_palette.cardRaised;
}
QColor ThemeController::cardBorder() const
{
    return m_palette.cardBorder;
}
QColor ThemeController::control() const
{
    return m_palette.control;
}
QColor ThemeController::controlHover() const
{
    return m_palette.controlHover;
}
QColor ThemeController::controlPressed() const
{
    return m_palette.controlPressed;
}
QColor ThemeController::track() const
{
    return m_palette.track;
}
QColor ThemeController::divider() const
{
    return m_palette.divider;
}
QColor ThemeController::hover() const
{
    return m_palette.hover;
}
QColor ThemeController::textStrong() const
{
    return m_palette.textStrong;
}
QColor ThemeController::text() const
{
    return m_palette.text;
}
QColor ThemeController::textSecondary() const
{
    return m_palette.textSecondary;
}
QColor ThemeController::textMuted() const
{
    return m_palette.textMuted;
}
QColor ThemeController::textDisabled() const
{
    return m_palette.textDisabled;
}
QColor ThemeController::icon() const
{
    return m_palette.icon;
}
QColor ThemeController::accent() const
{
    return m_accent;
}
QColor ThemeController::accentHover() const
{
    return isLight() ? m_accent.darker( 112 ) : m_accent.lighter( 118 );
}
QColor ThemeController::accentSoft() const
{
    return withAlpha( m_accent, isLight() ? 0.14 : 0.18 );
}
QColor ThemeController::accentMuted() const
{
    return mixColors( m_palette.card, m_accent, 0.32 );
}
QColor ThemeController::onAccent() const
{
    return luminance( m_accent ) > 0.6 ? QColor( "#0b1018" )
                                       : QColor( "#ffffff" );
}
QColor ThemeController::success() const
{
    return m_palette.success;
}
QColor ThemeController::warning() const
{
    return m_palette.warning;
}
QColor ThemeController::danger() const
{
    return m_palette.danger;
}
QColor ThemeController::info() const
{
    return m_accent;
}
QColor ThemeController::shadow() const
{
    return m_palette.shadow;
}
bool ThemeController::isLight() const
{
    return themeMode() == Light;
}

QColor ThemeController::withAlpha( const QColor& color, double alpha ) const
{
    QColor c = color;
    c.setAlphaF( static_cast<float>( std::clamp( alpha, 0.0, 1.0 ) ) );
    return c;
}

QColor ThemeController::mix( const QColor& a, const QColor& b, double t ) const
{
    return mixColors( a, b, t );
}

QStringList ThemeController::accentPresets() const
{
    // Blue, teal, green, amber, orange, red, graphite: distinct hues with
    // enough contrast on both dark and light surfaces.
    return { "#3b8eea", "#1fa69a", "#2f9e5b", "#d4a017",
             "#e07a2f", "#d9534f", "#7d8796" };
}

// ------------------------------------------------------------------ metrics

double ThemeController::densityFactor() const
{
    switch ( density() )
    {
    case Compact:
        return 0.86;
    case Spacious:
        return 1.14;
    default:
        return 1.0;
    }
}

double ThemeController::radius() const
{
    return cornerRadius();
}
double ThemeController::radiusSmall() const
{
    return std::max( 2.0, std::round( cornerRadius() * 0.75 ) );
}
double ThemeController::controlHeight() const
{
    return std::round( 40.0 * elementScale() * densityFactor() );
}
double ThemeController::rowHeight() const
{
    return std::round( 54.0 * elementScale() * densityFactor() );
}
double ThemeController::spacing() const
{
    return std::round( 12.0 * densityFactor() );
}
double ThemeController::cardPadding() const
{
    return std::round( 20.0 * densityFactor() );
}
double ThemeController::pageMargin() const
{
    return std::round( 32.0 * densityFactor() );
}
double ThemeController::fontCaption() const
{
    return 12.5 * textScale();
}
double ThemeController::fontBody() const
{
    return 15.0 * textScale();
}
double ThemeController::fontSubtitle() const
{
    return 16.0 * textScale();
}
double ThemeController::fontTitle() const
{
    return 17.0 * textScale();
}
double ThemeController::fontHeadline() const
{
    return 22.0 * textScale();
}
double ThemeController::fontDisplay() const
{
    return 28.0 * textScale();
}
int ThemeController::durationFast() const
{
    return animationsEnabled() ? 100 : 0;
}
int ThemeController::durationNormal() const
{
    return animationsEnabled() ? 160 : 0;
}

} // namespace advsettings
