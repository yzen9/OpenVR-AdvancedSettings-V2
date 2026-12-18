import QtQuick
import ovras.advsettings
import "../motion_page"
import "../orient_page"
import "../rotation_page"
import "../chaperone_page"

// Playspace movement, orientation, turning and the chaperone.
TabPage {
    title: qsTr("Playspace & Tracking")
    subtitle: qsTr("Move, turn and align your space, and tune the chaperone bounds")
    tabs: [qsTr("Movement"), qsTr("Orientation"), qsTr("Turning"), qsTr("Chaperone")]

    MotionPage {
        stackView: mainView
        embedded: true
    }
    OrientPage {
        stackView: mainView
        embedded: true
    }
    RotationPage {
        stackView: mainView
        embedded: true
    }
    ChaperonePage {
        stackView: mainView
        embedded: true
    }
}
