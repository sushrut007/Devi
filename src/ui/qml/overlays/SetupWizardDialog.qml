import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

Dialog {
    id: wizard
    modal: true
    anchors.centerIn: Overlay.overlay
    width: Math.min(parent ? parent.width - 48 : 660, 660)
    height: Math.min(parent ? parent.height - 48 : 520, 520)
    visible: appVM.showWizard
    closePolicy: Popup.NoAutoClose

    property int step: 0

    background: Rectangle {
        color: theme.surfaceElevated
        border.color: theme.line
        radius: 18
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 16

        RowLayout {
            Layout.fillWidth: true
            Text {
                text: "Welcome to Devi (" + (wizard.step + 1) + "/4)"
                color: theme.ink
                font.pixelSize: 20
                font.weight: Font.DemiBold
                Layout.fillWidth: true
            }
            DeviButton {
                text: "Skip Setup"
                variant: "ghost"
                onClicked: appVM.finishWizard()
            }
        }

        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: wizard.step

            // Step 1: Welcome
            ColumnLayout {
                spacing: 12
                Text {
                    text: "Your native, fast, privacy-first Windows voice & screen assistant."
                    color: theme.ink; font.pixelSize: 16; font.weight: Font.Medium; wrapMode: Text.WordWrap; Layout.fillWidth: true
                }
                Text {
                    text: "• Mode A (Dictation): Local speech-to-text via Vanni pasted into any focused app.\n" +
                          "• Mode B (AI Command): Understands natural English, Hindi, or Hinglish and automates desktop tasks safely.\n" +
                          "• Local Wake Word: Say \"Hey Devi\" hands-free without uploading raw microphone audio."
                    color: theme.muted; font.pixelSize: 14; lineHeight: 1.5; wrapMode: Text.WordWrap; Layout.fillWidth: true
                }
                Item { Layout.fillHeight: true }
            }

            // Step 2: Microphone Check
            ColumnLayout {
                spacing: 12
                Text { text: "Step 2: Microphone Check"; color: theme.ink; font.pixelSize: 16; font.weight: Font.Medium }
                ComboBox {
                    Layout.fillWidth: true
                    model: appVM.microphones
                    onActivated: appVM.microphoneEndpointId = currentText
                }
                RowLayout {
                    Layout.fillWidth: true
                    Text { text: "Live Input Level:"; color: theme.muted }
                    Rectangle {
                        Layout.fillWidth: true; height: 8; radius: 4; color: theme.hover
                        Rectangle { width: parent.width * appVM.micLevel; height: parent.height; radius: 4; color: theme.good }
                    }
                }
                DeviButton { text: "Open Windows Microphone Privacy"; onClicked: appVM.openWindowsMicPrivacy() }
                Item { Layout.fillHeight: true }
            }

            // Step 3: Speech Model
            ColumnLayout {
                spacing: 12
                Text { text: "Step 3: Local Speech Model (Vanni)"; color: theme.ink; font.pixelSize: 16; font.weight: Font.Medium }
                Text {
                    text: appVM.speechReady
                          ? "Local Whisper + Silero VAD model is ready."
                          : "Download the recommended Base Q8 (~150 MB) model or import existing models from Vanni."
                    color: theme.muted; wrapMode: Text.WordWrap; Layout.fillWidth: true
                }
                RowLayout {
                    spacing: 10
                    DeviButton {
                        visible: appVM.vanniModelsAvailable
                        text: "Import from Vanni"
                        variant: "primary"
                        onClicked: appVM.importModelsFromVanni()
                    }
                    DeviButton {
                        text: appVM.modelDownloading ? "Downloading..." : "Download Recommended (base-q8)"
                        variant: "primary"
                        enabled: !appVM.modelDownloading
                        onClicked: appVM.downloadModel("base-q8")
                    }
                }
                ProgressBar { visible: appVM.modelDownloading; Layout.fillWidth: true; value: appVM.modelDownloadProgress }
                Item { Layout.fillHeight: true }
            }

            // Step 4: AI Provider
            ColumnLayout {
                spacing: 12
                Text { text: "Step 4: Connect AI Provider (Optional for Dictation-Only)"; color: theme.ink; font.pixelSize: 16; font.weight: Font.Medium }
                Text {
                    text: "Choose Google Gemini, OpenRouter, OpenAI, or Local Ollama. You can also configure or change this anytime in Connections."
                    color: theme.muted; wrapMode: Text.WordWrap; Layout.fillWidth: true
                }
                DeviButton {
                    text: "Configure AI Connections Now"
                    variant: "primary"
                    onClicked: {
                        appVM.finishWizard()
                        appVM.currentPage = "connections"
                    }
                }
                Item { Layout.fillHeight: true }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            DeviButton {
                text: "Back"
                enabled: wizard.step > 0
                onClicked: wizard.step -= 1
            }
            Item { Layout.fillWidth: true }
            DeviButton {
                text: wizard.step < 3 ? "Next" : "Finish Setup"
                variant: "primary"
                onClicked: {
                    if (wizard.step < 3) wizard.step += 1
                    else appVM.finishWizard()
                }
            }
        }
    }
}
