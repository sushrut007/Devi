import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

Rectangle {
    id: overlay
    visible: appVM.voiceSessionActive
    radius: 16
    color: theme.surfaceElevated
    border.color: appVM.vadSpeechDetected ? theme.good : theme.accent
    border.width: 1.5

    implicitHeight: row.implicitHeight + 20

    RowLayout {
        id: row
        anchors.fill: parent
        anchors.margins: 12
        spacing: 12

        AudioWaveBar {
            active: true
            level: appVM.micLevel
            barCount: 7
            maxBarHeight: 28
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 2
            Text {
                text: appVM.voiceSessionPhase + (appVM.vadSpeechDetected ? " • Speech Detected" : "")
                color: theme.ink
                font.pixelSize: 14
                font.weight: Font.DemiBold
            }
            Text {
                text: appVM.liveTranscript.length > 0 ? appVM.liveTranscript : "Speak clearly..."
                color: theme.muted
                font.pixelSize: 12
                elide: Text.ElideRight
                Layout.fillWidth: true
            }
        }

        DeviButton {
            text: "Cancel"
            iconName: "stop"
            variant: "danger"
            onClicked: appVM.stopCurrentOperation()
        }
    }
}
