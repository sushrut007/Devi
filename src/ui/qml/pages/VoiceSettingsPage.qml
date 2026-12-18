import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

ScrollView {
    id: root
    contentWidth: availableWidth
    clip: true

    ColumnLayout {
        width: Math.min(root.availableWidth - 48, 800)
        anchors.horizontalCenter: parent.horizontalCenter
        spacing: 16

        Item { height: 8 }
        Text { text: "Voice & Wake Word Settings"; color: theme.ink; font.pixelSize: 24; font.weight: Font.DemiBold }

        Rectangle {
            visible: appVM.hotkeyConflictWarning.length > 0
            Layout.fillWidth: true
            color: Qt.rgba(0.95, 0.65, 0.1, 0.16)
            border.color: theme.warn
            radius: 10
            implicitHeight: conflictTxt.implicitHeight + 16
            Text {
                id: conflictTxt
                anchors.fill: parent
                anchors.margins: 8
                text: appVM.hotkeyConflictWarning
                color: theme.ink
                font.pixelSize: 13
            }
        }

        SectionCard {
            Layout.fillWidth: true
            title: "Microphone & Live Level"
            subtitle: "Audio stays local on your computer unless you explicitly authorize cloud features."

            RowLayout {
                Layout.fillWidth: true
                spacing: 10
                ComboBox {
                    id: micCombo
                    Layout.fillWidth: true
                    model: appVM.microphones
                    currentIndex: {
                        const idx = appVM.microphones.indexOf(appVM.microphoneEndpointId)
                        return idx >= 0 ? idx : 0
                    }
                    onActivated: appVM.microphoneEndpointId = currentText
                }
                DeviButton {
                    text: "Refresh"
                    onClicked: appVM.refreshMicrophones()
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 10
                Text { text: "Input Monitor:"; color: theme.muted; font.pixelSize: 13 }
                Rectangle {
                    Layout.fillWidth: true
                    height: 8
                    radius: 4
                    color: theme.hover
                    Rectangle {
                        width: parent.width * appVM.micLevel
                        height: parent.height
                        radius: 4
                        color: appVM.vadSpeechDetected ? theme.good : theme.accent
                    }
                }
            }
        }

        SectionCard {
            Layout.fillWidth: true
            title: "Voice Mode Hotkeys"
            subtitle: "Dictation types into your focused app; AI Command interprets and executes tasks."

            GridLayout {
                Layout.fillWidth: true
                columns: 2
                columnSpacing: 12
                rowSpacing: 10

                Text { text: "Mode A — Dictation Hotkey"; color: theme.ink }
                TextField {
                    Layout.fillWidth: true
                    text: appVM.dictationHotkey
                    color: theme.ink
                    onEditingFinished: appVM.dictationHotkey = text
                    background: Rectangle { color: theme.surfaceElevated; border.color: theme.line; radius: 8 }
                }

                Text { text: "Mode B — AI Command Hotkey"; color: theme.ink }
                TextField {
                    Layout.fillWidth: true
                    text: appVM.commandHotkey
                    color: theme.ink
                    onEditingFinished: appVM.commandHotkey = text
                    background: Rectangle { color: theme.surfaceElevated; border.color: theme.line; radius: 8 }
                }

                Text { text: "Floating Assistant Toggle"; color: theme.ink }
                TextField {
                    Layout.fillWidth: true
                    text: appVM.floatingBarHotkey
                    color: theme.ink
                    onEditingFinished: appVM.floatingBarHotkey = text
                    background: Rectangle { color: theme.surfaceElevated; border.color: theme.line; radius: 8 }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                Text { text: "Double-tap Dictation hotkey for hands-free capture"; color: theme.ink; Layout.fillWidth: true }
                DeviSwitch { checked: appVM.doubleTapHandsFree; onToggled: appVM.doubleTapHandsFree = checked }
            }

            RowLayout {
                Layout.fillWidth: true
                Text { text: "Play soft chimes when listening starts or stops"; color: theme.ink; Layout.fillWidth: true }
                DeviSwitch { checked: appVM.playAudioChimes; onToggled: appVM.playAudioChimes = checked }
            }
        }

        SectionCard {
            Layout.fillWidth: true
            title: "Local Wake Word"
            subtitle: "Runs 100% locally on the shared audio stream without continuous cloud uploads."

            RowLayout {
                Layout.fillWidth: true
                Text { text: "Enable Wake Word Listener"; color: theme.ink; Layout.fillWidth: true }
                DeviSwitch { checked: appVM.wakeWordEnabled; onToggled: appVM.wakeWordEnabled = checked }
            }

            RowLayout {
                Layout.fillWidth: true
                Text { text: "Activation Phrase"; color: theme.ink; Layout.fillWidth: true }
                ComboBox {
                    model: ["Hey Devi", "Hello Devi", "Okay Devi"]
                    currentIndex: Math.max(0, model.indexOf(appVM.wakeWordPhrase))
                    onActivated: appVM.wakeWordPhrase = currentText
                }
            }

            RowLayout {
                Layout.fillWidth: true
                Text { text: "Detection Sensitivity (" + Math.round(appVM.wakeWordSensitivity * 100) + "%)"; color: theme.ink; Layout.fillWidth: true }
                Slider {
                    from: 0.3; to: 0.95; stepSize: 0.05
                    value: appVM.wakeWordSensitivity
                    onMoved: appVM.wakeWordSensitivity = value
                }
            }
        }

        Item { height: 24 }
    }
}
