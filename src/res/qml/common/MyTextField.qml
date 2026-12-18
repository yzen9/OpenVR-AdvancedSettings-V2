import QtQuick 2.7
import QtQuick.Controls.Basic
import ovras.advsettings 1.0

TextField {
	property int keyBoardUID: 0
    property string savedText: ""
    property bool active: false
    id: myTextField
    color: Theme.textStrong
    selectionColor: Theme.accent
    selectedTextColor: Theme.onAccent
    placeholderTextColor: Theme.textMuted
    text: ""
    font.pointSize: Theme.fontBody
    leftPadding: 14
    rightPadding: 14
    topPadding: 8
    bottomPadding: 8
    implicitHeight: Math.max(Theme.controlHeight, 40)
    background: Button {
        hoverEnabled: true
        background: Rectangle {
            color: parent.hovered ? Theme.controlHover : Theme.surfaceAlt
            border.width: myTextField.activeFocus ? 2 : 1
            border.color: myTextField.activeFocus ? Theme.accent : Theme.cardBorder
            radius: Theme.radiusSmall
        }
        onClicked: {
            myTextField.forceActiveFocus()
            active = true;
        }
    }
    onActiveFocusChanged: {
        if (activeFocus) {
            active = true;
            if (!OverlayController.desktopMode) {
                OverlayController.showKeyboard(text, keyBoardUID)
            }
            //savedText = text
        }
        //When box loses focus apply changes
        else{
            myTextField.onInputEvent(text)
            active = false;
            if (!OverlayController.desktopMode) {
                OverlayController.hideKeyboard(keyBoardUID)
            }
        }
    }
    //Enter/Return drops focus, which applies the text via onActiveFocusChanged
    onAccepted: {
        myTextField.focus = false
    }
    function onInputEvent(input) {
        text = input
	}
    Connections {
        target: OverlayController

        function onSubmitLastTextField(value) {
            //value here is UID
            if(value == 0){
                active = false;
                return;
            }

            if(value == keyBoardUID && active == true){
                myTextField.onInputEvent(text)
                active = false;
            }
        }

        function onKeyBoardInputSignal(input, userValue) {
            if (userValue == keyBoardUID) {
                if(input == '\b'){
                    if (selectionStart !== selectionEnd) {
                        remove(selectionStart, selectionEnd)
                    } else if (cursorPosition > 0) {
                        remove(cursorPosition - 1, cursorPosition)
                    }
                    return
                }
                else if(input == '\x7f'){
                    if (selectionStart !== selectionEnd) {
                        remove(selectionStart, selectionEnd)
                    } else {
                        remove(cursorPosition, cursorPosition + 1)
                    }
                    return;
                }
                else if(input == '\n'){
                    if(!OverlayController.desktopMode){
                        //myTextField.onInputEvent(input)
                        myTextField.focus = false;
                    }
                    return;
                }
                else if(input=='\r'){
                    return;
                }
                else{
                    if (selectionStart !== selectionEnd) {
                        remove(selectionStart, selectionEnd)
                    }
                    insert(cursorPosition, input)
                }
                //if (myTextField.text !== input) {
                //    myTextField.onInputEvent(input)
                //}

            }
        }
    }
}
