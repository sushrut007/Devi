import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

ScrollView {
    id: root
    contentWidth: availableWidth
    clip: true

    property var cfg: appVM.getProviderConfig(appVM.editingProviderId)

    Connections {
        target: appVM
        function onEditingProviderIdChanged() {
            root.cfg = appVM.getProviderConfig(appVM.editingProviderId)
            baseUrlField.text = root.cfg.baseUrl || ""
            modelField.text = root.cfg.model || ""
            visionSwitch.checked = !!root.cfg.vision
            toolsSwitch.checked = !!root.cfg.tools
            apiKeyField.text = ""
        }
    }

    ColumnLayout {
        width: Math.min(root.availableWidth - 48, 760)
        anchors.horizontalCenter: parent.horizontalCenter
        spacing: 16

        Item { height: 8 }

        RowLayout {
            Layout.fillWidth: true
            DeviButton {
                text: "← Back to Connections"
                variant: "ghost"
                onClicked: appVM.currentPage = "connections"
            }
            Item { Layout.fillWidth: true }
        }

        Text {
            text: "Configure AI Provider: " + appVM.editingProviderId.toUpperCase()
            color: theme.ink
            font.pixelSize: 22
            font.weight: Font.DemiBold
        }

        SectionCard {
            Layout.fillWidth: true
            title: "Endpoint & Credentials"
            subtitle: "API keys are encrypted in Windows Credential Manager and never written to logs or plain settings files."

            Text { text: "Base URL"; color: theme.ink; font.pixelSize: 13; font.weight: Font.Medium }
            TextField {
                id: baseUrlField
                Layout.fillWidth: true
                text: root.cfg.baseUrl || ""
                color: theme.ink
                background: Rectangle { color: theme.surfaceElevated; border.color: theme.line; radius: 8 }
            }

            Text { text: "Model ID"; color: theme.ink; font.pixelSize: 13; font.weight: Font.Medium }
            TextField {
                id: modelField
                Layout.fillWidth: true
                text: root.cfg.model || ""
                color: theme.ink
                background: Rectangle { color: theme.surfaceElevated; border.color: theme.line; radius: 8 }
            }

            Text {
                text: root.cfg.hasKey
                      ? "API Key (stored securely — enter a new key to replace)"
                      : "API Key (not required for local Ollama)"
                color: theme.ink
                font.pixelSize: 13
                font.weight: Font.Medium
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                TextField {
                    id: apiKeyField
                    Layout.fillWidth: true
                    echoMode: TextInput.Password
                    placeholderText: root.cfg.hasKey ? "•••••••••••• (saved in Credential Manager)" : "Paste API key..."
                    placeholderTextColor: theme.muted
                    color: theme.ink
                    background: Rectangle { color: theme.surfaceElevated; border.color: theme.line; radius: 8 }
                }
                DeviButton {
                    text: "Remove Key"
                    variant: "danger"
                    visible: !!root.cfg.hasKey
                    onClicked: {
                        appVM.clearProviderApiKey(appVM.editingProviderId)
                        root.cfg = appVM.getProviderConfig(appVM.editingProviderId)
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                Text { text: "Enable Multimodal Vision (when authorized)"; color: theme.ink; Layout.fillWidth: true }
                DeviSwitch { id: visionSwitch; checked: !!root.cfg.vision }
            }

            RowLayout {
                Layout.fillWidth: true
                Text { text: "Enable Structured Tool / Function Calling"; color: theme.ink; Layout.fillWidth: true }
                DeviSwitch { id: toolsSwitch; checked: !!root.cfg.tools }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 10
                DeviButton {
                    text: "Save & Activate"
                    variant: "primary"
                    onClicked: {
                        appVM.saveProviderConfig(
                            appVM.editingProviderId,
                            baseUrlField.text,
                            modelField.text,
                            visionSwitch.checked,
                            toolsSwitch.checked,
                            apiKeyField.text
                        )
                        apiKeyField.text = ""
                        root.cfg = appVM.getProviderConfig(appVM.editingProviderId)
                    }
                }
                DeviButton {
                    text: appVM.testingConnection ? "Testing..." : "Test Connection"
                    enabled: !appVM.testingConnection
                    onClicked: appVM.testProviderConnection(appVM.editingProviderId)
                }
            }

            Rectangle {
                visible: appVM.connectionTestResult.length > 0
                Layout.fillWidth: true
                radius: 8
                color: appVM.connectionTestOk ? Qt.rgba(0.1, 0.7, 0.4, 0.14) : Qt.rgba(0.9, 0.3, 0.3, 0.14)
                border.color: appVM.connectionTestOk ? theme.good : theme.danger
                implicitHeight: testLbl.implicitHeight + 16
                Text {
                    id: testLbl
                    anchors.fill: parent
                    anchors.margins: 8
                    text: appVM.connectionTestResult
                    color: theme.ink
                    wrapMode: Text.WordWrap
                    font.pixelSize: 12
                }
            }
        }

        Item { height: 24 }
    }
}
