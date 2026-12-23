#include <QFontDatabase>
// QML preview tool (development only, never shipped).
//
// Renders the real V2 QML with the real ThemeController and generated QML
// stand-ins for the other controllers, then saves a screenshot. Lets the UI
// be checked on machines without SteamVR or a headset.
//
//   ovras_ui_preview --qml <src/res/qml> --stubs <dir> --out shot.png
//                    [--tab dashboard] [--sub 0] [--theme 0|1|2]
//                    [--accent #3d9bff] [--delay 600]
#include <QCommandLineParser>
#include <QDir>
#include <QGuiApplication>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QTimer>
#include <QTranslator>
#include <iostream>
#include "../../src/tabcontrollers/ThemeController.h"

int main( int argc, char* argv[] )
{
    QQuickWindow::setGraphicsApi( QSGRendererInterface::Software );
    QGuiApplication app( argc, argv );
    // Same interface font as the application.
    for ( const char* f : { "Inter-Regular.ttf",
                            "Inter-Medium.ttf",
                            "Inter-SemiBold.ttf",
                            "Inter-Bold.ttf" } )
    {
        const int id = QFontDatabase::addApplicationFont(
            QStringLiteral( OVRAS_SOURCE_DIR "/third-party/inter/" ) + f );
        const auto families = QFontDatabase::applicationFontFamilies( id );
        if ( !families.isEmpty() )
        {
            QFont font( families.first() );
            QGuiApplication::setFont( font );
        }
    }

    QCommandLineParser parser;
    parser.addHelpOption();
    QCommandLineOption qmlDir( "qml", "QML source folder", "dir" );
    QCommandLineOption stubDir( "stubs", "Generated stub folder", "dir" );
    QCommandLineOption out( "out", "Screenshot path", "file" );
    QCommandLineOption tab( "tab", "Tab key", "key", "dashboard" );
    QCommandLineOption sub( "sub", "Sub-tab index", "index", "0" );
    QCommandLineOption theme( "theme", "Theme mode", "mode", "0" );
    QCommandLineOption accent( "accent", "Accent colour", "color", "#3d9bff" );
    QCommandLineOption delay(
        "delay", "Delay before capture (ms)", "ms", "700" );
    QCommandLineOption scroll( "scroll", "Scroll the page (px)", "px", "0" );
    QCommandLineOption translation(
        "translation", "Compiled translation (.qm)", "file" );
    parser.addOptions( { qmlDir,
                         stubDir,
                         out,
                         tab,
                         sub,
                         theme,
                         accent,
                         delay,
                         scroll,
                         translation } );
    parser.process( app );

    QTranslator translator;
    if ( parser.isSet( translation )
         && translator.load( parser.value( translation ) ) )
    {
        QGuiApplication::installTranslator( &translator );
    }

    static advsettings::ThemeController themeController;
    themeController.initStage1();
    themeController.setThemeMode( parser.value( theme ).toInt() );
    themeController.setAccentColorName( parser.value( accent ) );

    qmlRegisterSingletonType<advsettings::ThemeController>(
        "ovras.advsettings",
        1,
        0,
        "Theme",
        []( QQmlEngine*, QJSEngine* ) -> QObject*
        {
            QQmlEngine::setObjectOwnership( &themeController,
                                            QQmlEngine::CppOwnership );
            return &themeController;
        } );
    const QDir stubs( parser.value( stubDir ) );
    for ( const auto& file : stubs.entryList( { "*.qml" }, QDir::Files ) )
    {
        qmlRegisterSingletonType( QUrl::fromLocalFile( stubs.filePath( file ) ),
                                  "ovras.advsettings",
                                  1,
                                  0,
                                  qPrintable( file.chopped( 4 ) ) );
    }

    QQmlEngine engine;
    engine.rootContext()->setContextProperty( "applicationVersion",
                                              "2.1.1-preview" );
    engine.rootContext()->setContextProperty( "vrRuntimePath", QUrl() );

    QQmlComponent component(
        &engine,
        QUrl::fromLocalFile( QDir( parser.value( qmlDir ) )
                                 .filePath( "common/mainwidget.qml" ) ) );
    for ( const auto& e : component.errors() )
    {
        std::cerr << "QML error: " << e.toString().toStdString() << "\n";
    }
    auto* rootItem = qobject_cast<QQuickItem*>( component.create() );
    if ( !rootItem )
    {
        return 1;
    }
    QQuickWindow window;
    window.resize( static_cast<int>( rootItem->width() ),
                   static_cast<int>( rootItem->height() ) );
    rootItem->setParentItem( window.contentItem() );
    window.show();

    QMetaObject::invokeMethod( rootItem,
                               "showTab",
                               Q_ARG( QVariant, parser.value( tab ) ),
                               Q_ARG( QVariant, parser.value( sub ).toInt() ) );

    QTimer::singleShot(
        parser.value( delay ).toInt(),
        [&]()
        {
            const int px = parser.value( scroll ).toInt();
            if ( px > 0 )
            {
                // Scroll every visible Flickable, used to capture long pages.
                for ( auto* f : rootItem->findChildren<QQuickItem*>() )
                {
                    if ( f->inherits( "QQuickFlickable" ) && f->isVisible() )
                    {
                        f->setProperty( "contentY", px );
                    }
                }
            }
            QTimer::singleShot( 300,
                                [&]()
                                {
                                    window.grabWindow().save(
                                        parser.value( out ) );
                                    app.quit();
                                } );
        } );
    return app.exec();
}
