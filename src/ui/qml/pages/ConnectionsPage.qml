import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

ScrollView {
    id: root
    contentWidth: availableWidth
    clip: true

    ColumnLayout {
        width: Math.min(root.availableWidth - 48, 840)
        anchors.horizontalCenter: parent.horizontalCenter
        spacing: 16

        Item { height: 8 }

        Text {
            text: "AI Connections"
            color: theme.ink
            font.pixelSize: 24
            font.weight: Font.DemiBold
        }
        Text {
            text: "Choose how Devi reasons and interprets complex tasks. Speech transcription always runs locally via Vanni; AI reasoning runs on your chosen cloud provider or local Ollama server."
            color: theme.muted
            font.pixelSize: 13
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }

        Repeater {
            model: appVM.providerCards
            delegate: SectionCard {
                required property var modelData
                Layout.fillWidth: true
                title: modelData.name
                subtitle: modelData.subtitle

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10

                    StatusBadge {
                        label: modelData.active ? "Active Provider" : (modelData.configured ? "Configured" : "Key Missing")
                        dotColor: modelData.active ? theme.good : (modelData.configured ? theme.accent : theme.warn)
                    }

                    Text {
                        text: "Model: " + modelData.model
                        color: theme.muted
                        font.pixelSize: 12
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }

                    DeviButton {
                        text: modelData.active ? "Active" : "Set Active"
                        variant: modelData.active ? "primary" : "secondary"
                        enabled: !modelData.active
                        onClicked: appVM.activeProviderId = modelData.id
                    }

                    DeviButton {
                        text: "Configure"
                        onClicked: appVM.openProviderConfig(modelData.id)
                    }
                }
            }
        }

        Item { height: 24 }
    }
}
