#pragma once

#include <QColor>
#include <QObject>
#include <openvr.h>

// application namespace
namespace advsettings
{
// Visual identity of the V2 interface. Every QML component reads its colors,
// radii, spacing and font sizes from the "Theme" singleton so that one change
// here restyles the whole overlay and desktop window.
//
// Appearance values are persisted through the regular settings system
// ([interfaceSettings] group). The overlay width and alpha are applied to the
// real OpenVR dashboard overlay through IVROverlay.
class ThemeController : public QObject
{
    Q_OBJECT

    // User facing appearance settings.
    Q_PROPERTY( int themeMode READ themeMode WRITE setThemeMode NOTIFY
                    themeModeChanged )
    Q_PROPERTY( int surfaceTint READ surfaceTint WRITE setSurfaceTint NOTIFY
                    surfaceTintChanged )
    Q_PROPERTY( QString accentColorName READ accentColorName WRITE
                    setAccentColorName NOTIFY accentColorNameChanged )
    Q_PROPERTY( int cardStyle READ cardStyle WRITE setCardStyle NOTIFY
                    cardStyleChanged )
    Q_PROPERTY( int density READ density WRITE setDensity NOTIFY
                    densityChanged )
    Q_PROPERTY( int indicatorStyle READ indicatorStyle WRITE
                    setIndicatorStyle NOTIFY indicatorStyleChanged )
    Q_PROPERTY( double cornerRadius READ cornerRadius WRITE setCornerRadius
                    NOTIFY cornerRadiusChanged )
    Q_PROPERTY( double textScale READ textScale WRITE setTextScale NOTIFY
                    textScaleChanged )
    Q_PROPERTY( double elementScale READ elementScale WRITE setElementScale
                    NOTIFY elementScaleChanged )
    Q_PROPERTY( bool animationsEnabled READ animationsEnabled WRITE
                    setAnimationsEnabled NOTIFY animationsEnabledChanged )
    Q_PROPERTY( double overlayWidth READ overlayWidth WRITE setOverlayWidth
                    NOTIFY overlayWidthChanged )
    Q_PROPERTY( double overlayAlpha READ overlayAlpha WRITE setOverlayAlpha
                    NOTIFY overlayAlphaChanged )
    Q_PROPERTY( bool notificationsEnabled READ notificationsEnabled WRITE
                    setNotificationsEnabled NOTIFY notificationsEnabledChanged )
    // False in desktop mode, where there is no VR overlay to resize.
    Q_PROPERTY( bool overlayControlsAvailable READ overlayControlsAvailable
                    NOTIFY overlayControlsAvailableChanged )

    // Derived palette. All of these change together with paletteChanged.
    Q_PROPERTY( QColor background READ background NOTIFY paletteChanged )
    Q_PROPERTY( QColor surface READ surface NOTIFY paletteChanged )
    Q_PROPERTY( QColor surfaceAlt READ surfaceAlt NOTIFY paletteChanged )
    Q_PROPERTY( QColor card READ card NOTIFY paletteChanged )
    Q_PROPERTY( QColor cardRaised READ cardRaised NOTIFY paletteChanged )
    Q_PROPERTY( QColor cardBorder READ cardBorder NOTIFY paletteChanged )
    Q_PROPERTY( QColor control READ control NOTIFY paletteChanged )
    Q_PROPERTY( QColor controlHover READ controlHover NOTIFY paletteChanged )
    Q_PROPERTY( QColor controlPressed READ controlPressed NOTIFY
                    paletteChanged )
    Q_PROPERTY( QColor track READ track NOTIFY paletteChanged )
    Q_PROPERTY( QColor divider READ divider NOTIFY paletteChanged )
    Q_PROPERTY( QColor hover READ hover NOTIFY paletteChanged )
    Q_PROPERTY( QColor textStrong READ textStrong NOTIFY paletteChanged )
    Q_PROPERTY( QColor text READ text NOTIFY paletteChanged )
    Q_PROPERTY( QColor textSecondary READ textSecondary NOTIFY
                    paletteChanged )
    Q_PROPERTY( QColor textMuted READ textMuted NOTIFY paletteChanged )
    Q_PROPERTY( QColor textDisabled READ textDisabled NOTIFY paletteChanged )
    Q_PROPERTY( QColor icon READ icon NOTIFY paletteChanged )
    Q_PROPERTY( QColor accent READ accent NOTIFY paletteChanged )
    Q_PROPERTY( QColor accentHover READ accentHover NOTIFY paletteChanged )
    Q_PROPERTY( QColor accentSoft READ accentSoft NOTIFY paletteChanged )
    Q_PROPERTY( QColor accentMuted READ accentMuted NOTIFY paletteChanged )
    Q_PROPERTY( QColor onAccent READ onAccent NOTIFY paletteChanged )
    Q_PROPERTY( QColor success READ success NOTIFY paletteChanged )
    Q_PROPERTY( QColor warning READ warning NOTIFY paletteChanged )
    Q_PROPERTY( QColor danger READ danger NOTIFY paletteChanged )
    Q_PROPERTY( QColor info READ info NOTIFY paletteChanged )
    Q_PROPERTY( QColor shadow READ shadow NOTIFY paletteChanged )
    Q_PROPERTY( bool isLight READ isLight NOTIFY paletteChanged )

    // Derived metrics.
    Q_PROPERTY( double radius READ radius NOTIFY metricsChanged )
    Q_PROPERTY( double radiusSmall READ radiusSmall NOTIFY metricsChanged )
    Q_PROPERTY( double controlHeight READ controlHeight NOTIFY metricsChanged )
    Q_PROPERTY( double rowHeight READ rowHeight NOTIFY metricsChanged )
    Q_PROPERTY( double spacing READ spacing NOTIFY metricsChanged )
    Q_PROPERTY( double cardPadding READ cardPadding NOTIFY metricsChanged )
    Q_PROPERTY( double pageMargin READ pageMargin NOTIFY metricsChanged )
    Q_PROPERTY( double fontCaption READ fontCaption NOTIFY metricsChanged )
    Q_PROPERTY( double fontBody READ fontBody NOTIFY metricsChanged )
    Q_PROPERTY( double fontSubtitle READ fontSubtitle NOTIFY metricsChanged )
    Q_PROPERTY( double fontTitle READ fontTitle NOTIFY metricsChanged )
    Q_PROPERTY( double fontHeadline READ fontHeadline NOTIFY metricsChanged )
    Q_PROPERTY( double fontDisplay READ fontDisplay NOTIFY metricsChanged )
    Q_PROPERTY( int durationFast READ durationFast NOTIFY metricsChanged )
    Q_PROPERTY( int durationNormal READ durationNormal NOTIFY metricsChanged )

public:
    enum ThemeMode
    {
        Dark = 0,
        Light = 1,
        Amoled = 2,
    };
    Q_ENUM( ThemeMode )

    enum CardStyle
    {
        Elevated = 0,
        Outlined = 1,
        Flat = 2,
    };
    Q_ENUM( CardStyle )

    enum Density
    {
        Compact = 0,
        Comfortable = 1,
        Spacious = 2,
    };
    Q_ENUM( Density )

    // Validation ranges, shared with QML sliders.
    static constexpr double k_minCornerRadius = 0.0;
    static constexpr double k_maxCornerRadius = 24.0;
    static constexpr double k_minTextScale = 0.85;
    static constexpr double k_maxTextScale = 1.4;
    static constexpr double k_minElementScale = 0.9;
    static constexpr double k_maxElementScale = 1.3;
    static constexpr double k_minOverlayWidth = 1.5;
    static constexpr double k_maxOverlayWidth = 4.0;
    static constexpr double k_minOverlayAlpha = 0.5;
    static constexpr double k_maxOverlayAlpha = 1.0;

    void initStage1();
    // Called once the dashboard overlay exists (never in desktop mode).
    void setOverlayHandle( vr::VROverlayHandle_t handle );

    int themeMode() const;
    int surfaceTint() const;
    QString accentColorName() const;
    int cardStyle() const;
    int density() const;
    int indicatorStyle() const;
    double cornerRadius() const;
    double textScale() const;
    double elementScale() const;
    bool animationsEnabled() const;
    double overlayWidth() const;
    double overlayAlpha() const;
    bool overlayControlsAvailable() const;
    bool notificationsEnabled() const;

    QColor background() const;
    QColor surface() const;
    QColor surfaceAlt() const;
    QColor card() const;
    QColor cardRaised() const;
    QColor cardBorder() const;
    QColor control() const;
    QColor controlHover() const;
    QColor controlPressed() const;
    QColor track() const;
    QColor divider() const;
    QColor hover() const;
    QColor textStrong() const;
    QColor text() const;
    QColor textSecondary() const;
    QColor textMuted() const;
    QColor textDisabled() const;
    QColor icon() const;
    QColor accent() const;
    QColor accentHover() const;
    QColor accentSoft() const;
    QColor accentMuted() const;
    QColor onAccent() const;
    QColor success() const;
    QColor warning() const;
    QColor danger() const;
    QColor info() const;
    QColor shadow() const;
    bool isLight() const;

    double radius() const;
    double radiusSmall() const;
    double controlHeight() const;
    double rowHeight() const;
    double spacing() const;
    double cardPadding() const;
    double pageMargin() const;
    double fontCaption() const;
    double fontBody() const;
    double fontSubtitle() const;
    double fontTitle() const;
    double fontHeadline() const;
    double fontDisplay() const;
    int durationFast() const;
    int durationNormal() const;

    // Colour helpers for QML.
    Q_INVOKABLE QColor withAlpha( const QColor& color, double alpha ) const;
    Q_INVOKABLE QColor mix( const QColor& a, const QColor& b, double t ) const;
    // Accent presets offered by the Visuals page.
    Q_INVOKABLE QStringList accentPresets() const;

    // Pure helpers, exposed for unit tests.
    static QColor parseAccent( const QString& name );
    static double clampDouble( double value, double min, double max );
    static int clampInt( int value, int min, int max );

public slots:
    void setThemeMode( int value, bool notify = true );
    void setSurfaceTint( int value, bool notify = true );
    void setAccentColorName( QString value, bool notify = true );
    void setCardStyle( int value, bool notify = true );
    void setDensity( int value, bool notify = true );
    void setIndicatorStyle( int value, bool notify = true );
    void setCornerRadius( double value, bool notify = true );
    void setTextScale( double value, bool notify = true );
    void setElementScale( double value, bool notify = true );
    void setAnimationsEnabled( bool value, bool notify = true );
    void setOverlayWidth( double value, bool notify = true );
    void setOverlayAlpha( double value, bool notify = true );
    void setNotificationsEnabled( bool value, bool notify = true );
    // Restores every appearance setting to its V2 default.
    void resetAppearance();

signals:
    void themeModeChanged( int value );
    void surfaceTintChanged( int value );
    void accentColorNameChanged( QString value );
    void cardStyleChanged( int value );
    void densityChanged( int value );
    void indicatorStyleChanged( int value );
    void cornerRadiusChanged( double value );
    void textScaleChanged( double value );
    void elementScaleChanged( double value );
    void animationsEnabledChanged( bool value );
    void overlayWidthChanged( double value );
    void overlayAlphaChanged( double value );
    void overlayControlsAvailableChanged( bool value );
    void notificationsEnabledChanged( bool value );
    void paletteChanged();
    void metricsChanged();

private:
    struct Palette
    {
        QColor background, surface, surfaceAlt, card, cardRaised, cardBorder,
            control, controlHover, controlPressed, track, divider, hover,
            textStrong, text, textSecondary, textMuted, textDisabled, icon,
            success, warning, danger, shadow;
    };

    void rebuildPalette();
    void applyOverlayProperties();
    double densityFactor() const;

    Palette m_palette;
    QColor m_accent;
    vr::VROverlayHandle_t m_overlayHandle = vr::k_ulOverlayHandleInvalid;
};

} // namespace advsettings
