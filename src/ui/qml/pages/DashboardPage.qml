import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

ScrollView {
    id: root
    contentWidth: availableWidth
    clip: true

    ColumnLayout {
        width: Math.min(root.availableWidth - 48, 860)
        anchors.horizontalCenter: parent.horizontalCenter
        spacing: 20

        Item { height: 12 }

        // Hero status & wave
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 12

            AudioWaveBar {
                Layout.alignment: Qt.AlignHCenter
                active: appVM.voiceSessionActive || appVM.isBusy
                level: appVM.micLevel
                maxBarHeight: 46
            }

            Text {
                text: appVM.voiceSessionActive ? appVM.voiceSessionPhase : "What can Devi do for you?"
                color: theme.ink
                font.pixelSize: 28
                font.weight: Font.DemiBold
                horizontalAlignment: Text.AlignHCenter
                Layout.fillWidth: true
            }

            Text {
                text: appVM.voiceMode === 0
                      ? "Dictation mode active — speech types into your focused app via Vanni."
                      : "AI Command mode active — speak or type an instruction for Devi."
                color: theme.muted
                font.pixelSize: 14
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
        }

        // Mode A vs Mode B Switcher + Command Input Bar
        Rectangle {
            Layout.fillWidth: true
            color: theme.surface
            border.color: commandInput.activeFocus ? theme.accent : theme.line
            border.width: 1.5
            radius: 16
            implicitHeight: inputCol.implicitHeight + 20

            ColumnLayout {
                id: inputCol
                anchors {
                    left: parent.left
                    right: parent.right
                    top: parent.top
                    margins: 12
                }
                spacing: 10

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10

                    TextField {
                        id: commandInput
                        Layout.fillWidth: true
                        placeholderText: appVM.voiceMode === 0
                                         ? "Switch to AI Command mode or press Dictate hotkey..."
                                         : "Ask Devi to open an app, explain your screen, or automate a task..."
                        placeholderTextColor: theme.muted
                        color: theme.ink
                        font.pixelSize: 14
                        background: Item {}
                        onAccepted: {
                            if (text.trim().length > 0) {
                                appVM.submitTextCommand(text)
                                text = ""
                            }
                        }
                    }

                    DeviButton {
                        iconName: "mic"
                        variant: appVM.voiceSessionActive ? "danger" : "secondary"
                        text: appVM.voiceSessionActive ? "Stop" : "Voice"
                        onClicked: appVM.toggleVoiceCapture()
                    }

                    DeviButton {
                        iconName: "send"
                        variant: "primary"
                        text: "Run"
                        enabled: commandInput.text.trim().length > 0 && !appVM.isBusy
                        onClicked: {
                            appVM.submitTextCommand(commandInput.text)
                            commandInput.text = ""
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    height: 1
                    color: theme.line
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8

                    Text {
                        text: "Voice Mode:"
                        color: theme.muted
                        font.pixelSize: 12
                    }

                    DeviButton {
                        text: "Mode A: Dictation"
                        variant: appVM.voiceMode === 0 ? "primary" : "ghost"
                        implicitHeight: 28
                        onClicked: appVM.voiceMode = 0
                    }

                    DeviButton {
                        text: "Mode B: AI Command"
                        variant: appVM.voiceMode === 1 ? "primary" : "ghost"
                        implicitHeight: 28
                        onClicked: appVM.voiceMode = 1
                    }

                    Item { Layout.fillWidth: true }

                    Text {
                        text: "Mic Level"
                        color: theme.muted
                        font.pixelSize: 12
                    }
                    Rectangle {
                        width: 64
                        height: 6
                        radius: 3
                        color: theme.hover
                        Rectangle {
                            width: parent.width * appVM.micLevel
                            height: parent.height
                            radius: 3
                            color: appVM.vadSpeechDetected ? theme.good : theme.accent
                        }
                    }
                }
            }
        }

        // Quick Example Chips
        Flow {
            Layout.fillWidth: true
            spacing: 8
            Repeater {
                model: [
                    "Open Notepad and type meeting notes",
                    "Summarize what is on my screen",
                    "Open Calculator",
                    "Notepad kholo aur reminder likho"
                ]
                delegate: DeviButton {
                    required property string modelData
                    text: modelData
                    variant: "secondary"
                    implicitHeight: 32
                    onClicked: {
                        appVM.voiceMode = 1
                        appVM.submitTextCommand(modelData)
                    }
                }
            }
        }

        // Live AI Response / Automation Feedback Card
        SectionCard {
            Layout.fillWidth: true
            visible: appVM.liveTranscript.length > 0 || appVM.assistantReply.length > 0 || appVM.automationStatus.length > 0
            title: "Current Session"

            Text {
                visible: appVM.liveTranscript.length > 0
                text: "Heard: \"" + appVM.liveTranscript + "\""
                color: theme.muted
                font.pixelSize: 13
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
            Text {
                visible: appVM.assistantReply.length > 0
                text: appVM.assistantReply
                color: theme.ink
                font.pixelSize: 14
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
            Text {
                visible: appVM.automationStatus.length > 0
                text: "Automation: " + appVM.automationStatus
                color: theme.accent
                font.pixelSize: 13
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
        }

        // Readiness Cards Grid
        GridLayout {
            Layout.fillWidth: true
            columns: width > 680 ? 2 : 1
            columnSpacing: 14
            rowSpacing: 14

            SectionCard {
                Layout.fillWidth: true
                title: "Offline Speech Engine (Vanni)"
                subtitle: appVM.speechEngineStatus
                RowLayout {
                    spacing: 8
                    StatusBadge {
                        label: appVM.speechReady ? "Ready (Local)" : "Model Needed"
                        dotColor: appVM.speechReady ? theme.good : theme.warn
                    }
                    Item { Layout.fillWidth: true }
                    DeviButton {
                        text: "Manage Models"
                        onClicked: appVM.currentPage = "models"
                    }
                }
            }

            SectionCard {
                Layout.fillWidth: true
                title: "AI Reasoning Provider"
                subtitle: appVM.activeProviderName + " — " + appVM.connectionStatus
                RowLayout {
                    spacing: 8
                    StatusBadge {
                        label: appVM.activeProviderId === "local" ? "Local LLM" : "Cloud AI"
                        dotColor: appVM.connectionStatus === "Connected" ? theme.good : theme.accent
                    }
                    Item { Layout.fillWidth: true }
                    DeviButton {
                        text: "Configure"
                        onClicked: appVM.openProviderConfig(appVM.activeProviderId)
                    }
                }
            }

            SectionCard {
                Layout.fillWidth: true
                title: "Wake Word & Hotkeys"
                subtitle: "Dictate: " + appVM.dictationHotkey + "  |  Command: " + appVM.commandHotkey + "  |  Bar: " + appVM.floatingBarHotkey
                RowLayout {
                    spacing: 8
                    StatusBadge {
                        label: appVM.wakeWordEnabled ? ("Wake: " + appVM.wakeWordPhrase) : "Wake Word Off"
                        dotColor: appVM.wakeWordEnabled ? theme.good : theme.muted
                    }
                    Item { Layout.fillWidth: true }
                    DeviButton {
                        text: "Voice Settings"
                        onClicked: appVM.currentPage = "voice"
                    }
                }
            }

            SectionCard {
                Layout.fillWidth: true
                title: "Screen Awareness & Privacy"
                subtitle: appVM.screenAccessPaused
                          ? "Paused temporarily"
                          : (appVM.screenAwarenessEnabled ? "UI Automation active (local)" : "Disabled")
                RowLayout {
                    spacing: 8
                    DeviButton {
                        text: appVM.screenAccessPaused ? "Resume Screen" : "Pause Screen"
                        onClicked: appVM.screenAccessPaused = !appVM.screenAccessPaused
                    }
                    Item { Layout.fillWidth: true }
                    DeviButton {
                        text: "Privacy Controls"
                        onClicked: appVM.currentPage = "privacy"
                    }
                }
            }
        }

        Item { height: 24 }
    }
}
