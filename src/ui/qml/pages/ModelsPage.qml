import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

ScrollView {
    id: root
    contentWidth: availableWidth
    clip: true

    ColumnLayout {
        width: Math.min(root.availableWidth - 48, 820)
        anchors.horizontalCenter: parent.horizontalCenter
        spacing: 16

        Item { height: 8 }
        Text { text: "Speech Model Management (Vanni)"; color: theme.ink; font.pixelSize: 24; font.weight: Font.DemiBold }
        Text {
            text: "Local models directory: " + appVM.modelsDirectory
            color: theme.muted
            font.pixelSize: 12
            wrapMode: Text.WrapAnywhere
            Layout.fillWidth: true
        }

        SectionCard {
            visible: appVM.vanniModelsAvailable
            Layout.fillWidth: true
            title: "Existing Vanni Models Detected"
            subtitle: "Reuse already-downloaded Whisper / Silero VAD files from your Vanni folder without re-downloading."
            DeviButton {
                text: "Import Models from Vanni"
                variant: "primary"
                onClicked: appVM.importModelsFromVanni()
            }
        }

        SectionCard {
            visible: appVM.modelDownloading
            Layout.fillWidth: true
            title: "Downloading Speech Model"
            subtitle: appVM.modelDownloadStatus
            ProgressBar {
                Layout.fillWidth: true
                value: appVM.modelDownloadProgress
            }
            DeviButton {
                text: "Cancel Download"
                variant: "danger"
                onClicked: appVM.cancelModelDownload()
            }
        }

        Repeater {
            model: appVM.speechModels
            delegate: SectionCard {
                required property var modelData
                Layout.fillWidth: true
                title: modelData.title
                subtitle: modelData.hint + "  •  " + modelData.fileName + " (" + modelData.sizeLabel + ")"

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    StatusBadge {
                        label: appVM.selectedModelId === modelData.id
                               ? "Active"
                               : (modelData.installed ? "Downloaded" : "Not Downloaded")
                        dotColor: appVM.selectedModelId === modelData.id
                                  ? theme.good
                                  : (modelData.installed ? theme.accent : theme.muted)
                    }
                    Item { Layout.fillWidth: true }
                    DeviButton {
                        text: "Activate"
                        variant: "primary"
                        visible: !!modelData.installed && appVM.selectedModelId !== modelData.id
                        onClicked: appVM.selectedModelId = modelData.id
                    }
                    DeviButton {
                        text: "Download"
                        variant: "primary"
                        visible: !modelData.installed
                        enabled: !appVM.modelDownloading
                        onClicked: appVM.downloadModel(modelData.id)
                    }
                    DeviButton {
                        text: "Delete"
                        variant: "danger"
                        visible: !!modelData.installed
                        onClicked: appVM.deleteModel(modelData.id)
                    }
                }
            }
        }

        Item { height: 24 }
    }
}
