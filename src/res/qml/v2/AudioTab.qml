import QtQuick
import ovras.advsettings
import "../audio_page"

// Audio devices, mirroring, microphone, push-to-talk and audio profiles.
TabPage {
    title: qsTr("Audio")
    subtitle: qsTr("Playback and recording devices, mirroring and push-to-talk")

    AudioPage {
        stackView: mainView
        embedded: true
    }
}
