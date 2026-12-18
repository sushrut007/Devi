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
        Text { text: "Automation Settings"; color: theme.ink; font.pixelSize: 24; font.weight: Font.DemiBold }

        SectionCard {
            Layout.fillWidth: true
            title: "Desktop Action Execution"
            subtitle: "Control how Devi performs Windows UI Automation clicks, keystrokes, and application launches."

            RowLayout {
                Layout.fillWidth: true
                Text { text: "Allow Desktop Automation"; color: theme.ink; Layout.fillWidth: true }
                DeviSwitch { checked: appVM.automationEnabled; onToggled: appVM.automationEnabled = checked }
            }

            RowLayout {
                Layout.fillWidth: true
                Text { text: "Approval Policy"; color: theme.ink; Layout.fillWidth: true }
                ComboBox {
                    model: ["Ask Before Every Action", "Ask for Medium & High Risk", "Ask for High Risk Only (Recommended)"]
                    currentIndex: appVM.approvalPolicy
                    onActivated: appVM.approvalPolicy = currentIndex
                }
            }

            RowLayout {
                Layout.fillWidth: true
                Text { text: "Action Timeout (" + (appVM.automationStepTimeoutMs / 1000) + "s)"; color: theme.ink; Layout.fillWidth: true }
                Slider {
                    from: 3000; to: 30000; stepSize: 1000
                    value: appVM.automationStepTimeoutMs
                    onMoved: appVM.automationStepTimeoutMs = value
                }
            }

            RowLayout {
                Layout.fillWidth: true
                Text { text: "Emergency Stop Shortcut"; color: theme.ink; Layout.fillWidth: true }
                TextField {
                    text: appVM.emergencyStopHotkey
                    color: theme.ink
                    onEditingFinished: appVM.emergencyStopHotkey = text
                    background: Rectangle { color: theme.surfaceElevated; border.color: theme.line; radius: 8 }
                }
            }
        }

        SectionCard {
            Layout.fillWidth: true
            title: "Consequential Action Safeguards"
            subtitle: "High-risk actions (deleting files, sending messages, purchases, security changes, arbitrary shell commands) always require explicit confirmation."
            StatusBadge {
                label: "Schema Validation & Emergency Stop Enforced"
                dotColor: theme.good
            }
        }

        Item { height: 24 }
    }
}
