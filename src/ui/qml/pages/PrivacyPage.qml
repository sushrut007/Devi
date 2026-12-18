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
        Text { text: "Privacy & Permissions"; color: theme.ink; font.pixelSize: 24; font.weight: Font.DemiBold }

        SectionCard {
            Layout.fillWidth: true
            title: "Screen Understanding & Cloud Vision"
            subtitle: "UI Automation text trees stay local until an AI command executes. Screenshots are never sent to external AI unless explicitly authorized below."

            RowLayout {
                Layout.fillWidth: true
                Text { text: "Allow Screen Awareness (Windows UIA)"; color: theme.ink; Layout.fillWidth: true }
                DeviSwitch { checked: appVM.screenAwarenessEnabled; onToggled: appVM.screenAwarenessEnabled = checked }
            }

            RowLayout {
                Layout.fillWidth: true
                Text { text: "Pause Screen Access Temporarily"; color: theme.ink; Layout.fillWidth: true }
                DeviSwitch { checked: appVM.screenAccessPaused; onToggled: appVM.screenAccessPaused = checked }
            }

            RowLayout {
                Layout.fillWidth: true
                Text { text: "Authorize Screenshots for Cloud Vision AI"; color: theme.ink; Layout.fillWidth: true }
                DeviSwitch { checked: appVM.cloudVisionAuthorized; onToggled: appVM.cloudVisionAuthorized = checked }
            }
        }

        SectionCard {
            Layout.fillWidth: true
            title: "Sensitive Applications Blocklist"
            subtitle: "Devi refuses screen inspection and automation when any matching process or window title is active."

            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                TextField {
                    id: blockInput
                    Layout.fillWidth: true
                    placeholderText: "e.g., 1password.exe or Bank"
                    placeholderTextColor: theme.muted
                    color: theme.ink
                    background: Rectangle { color: theme.surfaceElevated; border.color: theme.line; radius: 8 }
                }
                DeviButton {
                    text: "Add Rule"
                    variant: "primary"
                    onClicked: {
                        appVM.addBlockedApp(blockInput.text)
                        blockInput.text = ""
                    }
                }
            }

            Flow {
                Layout.fillWidth: true
                spacing: 6
                Repeater {
                    model: appVM.blockedApps
                    delegate: Rectangle {
                        required property string modelData
                        implicitWidth: chipRow.implicitWidth + 16
                        implicitHeight: 28
                        radius: 14
                        color: theme.surfaceElevated
                        border.color: theme.line
                        Row {
                            id: chipRow
                            anchors.centerIn: parent
                            spacing: 6
                            Text { text: modelData; color: theme.ink; font.pixelSize: 12 }
                            Text {
                                text: "×"
                                color: theme.danger
                                font.pixelSize: 14
                                font.bold: true
                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: appVM.removeBlockedApp(modelData)
                                }
                            }
                        }
                    }
                }
            }
        }

        SectionCard {
            Layout.fillWidth: true
            title: "System Permissions & Stored Data"
            RowLayout {
                Layout.fillWidth: true
                spacing: 10
                DeviButton {
                    text: "Windows Mic Privacy"
                    onClicked: appVM.openWindowsMicPrivacy()
                }
                DeviButton {
                    text: "Clear History"
                    onClicked: appVM.clearHistory()
                }
                DeviButton {
                    text: "Wipe Stored API Keys"
                    variant: "danger"
                    onClicked: appVM.wipeAllCredentials()
                }
            }
        }

        Item { height: 24 }
    }
}
