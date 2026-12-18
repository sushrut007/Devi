import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

Window {
    id: floatWin
    visible: appVM.floatingVisible
    width: expanded ? 404 : 322
    height: expanded ? Math.min(440, mainCol.implicitHeight + 16) : 54
    flags: Qt.Tool | Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint
    color: "transparent"
    title: "Devi Assistant"

    property bool manualExpand: false
    readonly property bool expanded: manualExpand || appVM.assistantReply.length > 0 || appVM.liveTranscript.length > 0 || appVM.automationStatus.length > 0

    Behavior on width { NumberAnimation { duration: 160; easing.type: Easing.OutCubic } }
    Behavior on height { NumberAnimation { duration: 160; easing.type: Easing.OutCubic } }

    onVisibleChanged: {
        if (visible) {
            const saved = appVM.floatingPosition
            const pt = (saved.x >= 0 && saved.y >= 0)
                ? floatHelper.clampToAvailableScreen(saved, floatWin.width, floatWin.height)
                : floatHelper.defaultBottomCenterPosition(floatWin.width, floatWin.height)
            floatWin.x = pt.x
            floatWin.y = pt.y
            floatHelper.applyNonActivatingStyle(floatWin, !barInput.activeFocus)
        }
    }

    onXChanged: if (visible) appVM.floatingPosition = Qt.point(x, y)
    onYChanged: if (visible) appVM.floatingPosition = Qt.point(x, y)

    Rectangle {
        anchors.fill: parent
        radius: 16
        color: theme.floatingBg
        border.color: theme.floatingBorder
        border.width: 1

        Keys.onEscapePressed: {
            if (appVM.isBusy || appVM.voiceSessionActive) {
                appVM.stopCurrentOperation()
            } else {
                appVM.floatingVisible = false
            }
        }

        ColumnLayout {
            id: mainCol
            anchors {
                left: parent.left
                right: parent.right
                top: parent.top
                margins: 8
            }
            spacing: 8

            RowLayout {
                Layout.fillWidth: true
                height: 38
                spacing: 8

                // Drag handle + Brand icon
                Item {
                    width: 28; height: 28
                    Image {
                        anchors.centerIn: parent
                        source: "qrc:/icons/devi.svg"
                        width: 24; height: 24
                        sourceSize.width: 48; sourceSize.height: 48
                    }
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.SizeAllCursor
                        onPressed: floatWin.startSystemMove()
                    }
                }

                // Mode Pill
                Rectangle {
                    implicitWidth: modeTxt.implicitWidth + 12
                    implicitHeight: 24
                    radius: 12
                    color: appVM.voiceMode === 0 ? theme.accentSoft : theme.hover
                    Text {
                        id: modeTxt
                        anchors.centerIn: parent
                        text: appVM.voiceMode === 0 ? "Dictate" : "AI"
                        color: theme.ink
                        font.pixelSize: 11
                        font.weight: Font.DemiBold
                    }
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: appVM.voiceMode = (appVM.voiceMode === 0 ? 1 : 0)
                    }
                }

                // Text Command Field (click activates typing cleanly; unfocus restores non-activating)
                TextField {
                    id: barInput
                    visible: !appVM.voiceSessionActive
                    Layout.fillWidth: true
                    placeholderText: appVM.voiceMode === 0 ? "Dictation active..." : "Ask Devi..."
                    placeholderTextColor: theme.muted
                    color: theme.ink
                    font.pixelSize: 13
                    background: Item {}
                    onActiveFocusChanged: {
                        floatHelper.applyNonActivatingStyle(floatWin, !activeFocus)
                    }
                    onAccepted: {
                        if (text.trim().length > 0) {
                            appVM.submitTextCommand(text)
                            text = ""
                        }
                    }
                }

                AudioWaveBar {
                    visible: appVM.voiceSessionActive
                    active: appVM.voiceSessionActive
                    level: appVM.micLevel
                    barCount: 7
                    maxBarHeight: 24
                    Layout.fillWidth: true
                }

                // Expand / Collapse toggle
                DeviButton {
                    text: floatWin.manualExpand ? "▾" : "▴"
                    variant: "ghost"
                    implicitWidth: 26; implicitHeight: 28
                    leftPadding: 0; rightPadding: 0
                    onClicked: floatWin.manualExpand = !floatWin.manualExpand
                }

                DeviButton {
                    visible: !appVM.isBusy
                    iconName: barInput.text.trim().length > 0 ? "send" : "mic"
                    variant: appVM.voiceSessionActive ? "danger" : "primary"
                    implicitWidth: 32; implicitHeight: 32
                    leftPadding: 0; rightPadding: 0
                    onClicked: {
                        if (barInput.text.trim().length > 0) {
                            appVM.submitTextCommand(barInput.text)
                            barInput.text = ""
                        } else {
                            appVM.toggleVoiceCapture()
                        }
                    }
                }

                DeviButton {
                    visible: appVM.isBusy || appVM.voiceSessionActive
                    iconName: "stop"
                    variant: "danger"
                    implicitWidth: 32; implicitHeight: 32
                    leftPadding: 0; rightPadding: 0
                    onClicked: appVM.stopCurrentOperation()
                }
            }

            // Expanded Output / Progress Drawer
            ColumnLayout {
                visible: floatWin.expanded
                Layout.fillWidth: true
                Layout.leftMargin: 6
                Layout.rightMargin: 6
                Layout.bottomMargin: 4
                spacing: 6

                Rectangle { Layout.fillWidth: true; height: 1; color: theme.line }

                Text {
                    visible: appVM.liveTranscript.length > 0
                    text: appVM.liveTranscript
                    color: theme.muted
                    font.pixelSize: 12
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
                Text {
                    visible: appVM.automationStatus.length > 0
                    text: appVM.automationStatus
                    color: theme.accent
                    font.pixelSize: 12
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
                ScrollView {
                    visible: appVM.assistantReply.length > 0
                    Layout.fillWidth: true
                    Layout.maximumHeight: 220
                    clip: true
                    Text {
                        width: floatWin.width - 40
                        text: appVM.assistantReply
                        color: theme.ink
                        font.pixelSize: 13
                        wrapMode: Text.WordWrap
                    }
                }
            }
        }
    }
}
