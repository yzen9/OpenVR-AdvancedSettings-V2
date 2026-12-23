#include "utils/setup.h"
#include "settings/settings.h"
#include "openvr/ovr_settings_wrapper.h"
#include "utils/translations.h"
#include "vrchat_performance/perf_session.h"

#include <QMessageBox>
#include <QQuickStyle>
#include <QtLogging>
#include <QtDebug>
#include <memory>
#include <stdexcept>

#ifdef _WIN64
#    include <windows.h>
#    include "vrchat_performance/elevated_helper_win.h"
extern "C" __declspec( dllexport ) DWORD NvOptimusEnablement = 0x00000001;
extern "C" __declspec( dllexport ) DWORD AmdPowerXpressRequestHighPerformance
    = 0x00000001;
#endif

int main( int argc, char* argv[] )
{
#ifdef _WIN64
    // Administrator step of the VRChat PCVR page. It shows nothing and touches
    // neither the log, the settings nor OpenVR.
    if ( argc == 3
         && qstrcmp( argv[1], vrchat_performance::k_helperArgument ) == 0 )
    {
        const QCoreApplication helper( argc, argv );
        return vrchat_performance::runElevatedHelper(
            QString::fromLocal8Bit( argv[2] ) );
    }
#endif
    setUpLogging();

    qInfo() << "Settings File: " << settings::initializeAndGetSettingsPath();

    qInfo().noquote() << QString::fromStdString(
        settings::getSettingsAndValues() );

    QCoreApplication::setAttribute( Qt::AA_Use96Dpi );
    //TODO check if Needed?
    //QCoreApplication::setAttribute( Qt::AA_UseDesktopOpenGL );
    MyQApplication mainEventLoop( argc, argv );
    mainEventLoop.setOrganizationName(
        application_strings::applicationOrganizationName );
    mainEventLoop.setApplicationName( application_strings::applicationName );
    mainEventLoop.setApplicationDisplayName(
        application_strings::applicationDisplayName );
    mainEventLoop.setApplicationVersion(
        application_strings::applicationVersionString );

    translations::initialize();

    // Waits for SteamVR to close, then finishes what the VRChat PCVR page
    // started. Must not open OpenVR, which would start SteamVR again.
    if ( argc == 3
         && qstrcmp( argv[1], vrchat_performance::k_steamVrJobArgument ) == 0 )
    {
        return vrchat_performance::runSteamVrJob(
            QString::fromLocal8Bit( argv[2] ), logDirectory() );
    }

    // The QML components are custom styled for Basic. Without this a
    // QApplication on Windows falls back to the native style, which ignores
    // that styling.
    QQuickStyle::setStyle( "Basic" );

    const auto commandLineArgs
        = argument::returnCommandLineParser( mainEventLoop );

    //Picks Graphics API, defaulting to vulkan/d3d11 for linux/win
    if ( commandLineArgs.graphicsApi )
    {
        QQuickWindow::setGraphicsApi( *commandLineArgs.graphicsApi );
    }
#ifdef __linux__
    else
    {
        QQuickWindow::setGraphicsApi( QSGRendererInterface::Vulkan );
    }
#endif
#ifdef _WIN32
    else
    {
        QQuickWindow::setGraphicsApi( QSGRendererInterface::Direct3D11 );
    }
#endif

    // It is important that either install_manifest or remove_manifest are true,
    // otherwise the handleManifests function will not behave properly.
    if ( commandLineArgs.forceInstallManifest
         || commandLineArgs.forceRemoveManifest )
    {
        manifest::handleManifests( commandLineArgs.forceInstallManifest,
                                   commandLineArgs.forceRemoveManifest );
    }

    if ( !openvr_init::initializeOpenVR(
             openvr_init::OpenVrInitializationType::Overlay ) )
    {
        QMessageBox::critical(
            nullptr,
            QCoreApplication::translate( "advsettings::OverlayController",
                                         "OpenVR Advanced Settings Overlay" ),
            QCoreApplication::translate( "advsettings::OverlayController",
                                         "Is OpenVR running?" ) );
        return ReturnErrorCode::OPENVR_INIT_ERROR;
    }

    // exitApp() is the only way out: it saves the settings and puts back what
    // was changed for the session.
    mainEventLoop.setQuitOnLastWindowClosed( false );
    try
    {
        QQmlEngine qmlEngine;

        // Just error checking to ensure QRC works properly
        //qDebug() << "list of qmldirs";
        //QDirIterator it( ":", QDirIterator::Subdirectories );
        //while ( it.hasNext() )
        //{
        //   qDebug() << it.next();
        //}

        std::unique_ptr<advsettings::OverlayController> controller(
            new advsettings::OverlayController( commandLineArgs.desktopMode,
                                                commandLineArgs.forceNoSound,
                                                qmlEngine,
                                                commandLineArgs.safeMode ) );
        //const auto url
        //    = QUrl( ":/qt/qml/AdvancedSettings/qml/common/mainwidget.qml" );
        QQmlComponent component(
            &qmlEngine, ":/qt/qml/AdvancedSettings/qml/common/mainwidget.qml" );
        // Declared after the controller so they are destroyed before it
        std::unique_ptr<QQuickWindow> desktopWindow;
        std::unique_ptr<QObject> quickObjOwner( component.create() );
        const auto errors = component.errors();
        for ( auto& e : errors )
        {
            qCritical() << "QML Error: "
                        << e.toString().toStdString(); //<< std::endl;
        }
        auto quickObj = qobject_cast<QQuickItem*>( quickObjOwner.get() );
        if ( !quickObj )
        {
            throw std::runtime_error( "The interface could not be loaded." );
        }
        controller->SetWidget( quickObj,
                               application_strings::applicationDisplayName,
                               application_strings::applicationKey );

        // Attempts to install the application manifest on all "regular" starts.
        if ( !commandLineArgs.forceNoManifest )
        {
            try
            {
                const auto manifestPath = paths::binaryDirectoryFindFile(
                    manifest::kVRManifestName );
                if ( !manifestPath.has_value() )
                {
                    throw std::runtime_error(
                        "Could not find applications manifest." );
                }
                else
                {
                    manifest::installApplicationManifest( *manifestPath );
                }
            }
            catch ( std::exception& e )
            {
                qCritical() << e.what();
            }
        }

        if ( commandLineArgs.desktopMode
             || settings::getSetting(
                 settings::BoolSetting::APPLICATION_desktopModeToggle ) )
        {
            //Qrhi seems to work automatically, it will default to system
            //default, or if using the launch option it will move to correct
            //rendering system
            qDebug() << "Desktop MODE!";
            desktopWindow = std::make_unique<QQuickWindow>();
            quickObj->setParentItem( desktopWindow->contentItem() );
            desktopWindow->setGeometry(
                0,
                0,
                static_cast<int>( quickObj->width() ),
                static_cast<int>( quickObj->height() ) );
            // Queued, the window must not be destroyed while it is closing
            QObject::connect( desktopWindow.get(),
                              &QQuickWindow::closing,
                              controller.get(),
                              &advsettings::OverlayController::exitApp,
                              Qt::QueuedConnection );
            desktopWindow->show();
        }
        if ( commandLineArgs.resetSettings )
        {
            // resets all settings if called
            ovr_settings_wrapper::resetAllSettings();
        }

        return mainEventLoop.exec();
    }
    catch ( const std::exception& e )
    {
        // qFatal() would abort() here, crashing instead of exiting cleanly.
        qCritical() << "Fatal error:" << e.what();
        return ReturnErrorCode::GENERAL_FAILURE;
    }
}
