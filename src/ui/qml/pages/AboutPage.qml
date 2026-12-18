import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

ScrollView {
    id: root
    contentWidth: availableWidth
    clip: true

    ColumnLayout {
        width: Math.min(root.availableWidth - 48, 780)
        anchors.horizontalCenter: parent.horizontalCenter
        spacing: 16

        Item { height: 8 }

        SectionCard {
            Layout.fillWidth: true
            RowLayout {
                Layout.fillWidth: true
                spacing: 16
                Image {
                    source: "qrc:/icons/devi.svg"
                    sourceSize.width: 56
                    sourceSize.height: 56
                    width: 56
                    height: 56
                }
                ColumnLayout {
                    spacing: 4
                    Text { text: "Devi AI Desktop Assistant"; color: theme.ink; font.pixelSize: 22; font.weight: Font.Bold }
                    Text { text: "Version " + appVM.appVersion + " • Native Qt 6 / C++20 • Windows x64"; color: theme.muted; font.pixelSize: 13 }
                }
            }
        }

        SectionCard {
            Layout.fillWidth: true
            title: "Architecture & Speech Attribution"
            subtitle: "Devi is licensed under the MIT License and integrates open-source native components."
            Text {
                text: "• Speech-to-Text Engine: Vanni (github.com/sushrut007/Vanni, MIT)\n" +
                      "• Whisper Inference: whisper.cpp & ggml (MIT)\n" +
                      "• Voice Activity Detection: Silero VAD via whisper.cpp (MIT)\n" +
                      "• Audio I/O: PortAudio WASAPI (MIT)\n" +
                      "• UI Framework: Qt 6 Quick & Widgets"
                color: theme.ink
                font.pixelSize: 13
                lineHeight: 1.45
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
        }

        SectionCard {
            Layout.fillWidth: true
            title: "Diagnostics"
            RowLayout {
                spacing: 10
                DeviButton {
                    text: "Copy Diagnostic Summary"
                    variant: "primary"
                    onClicked: appVM.copyToClipboard(appVM.exportDiagnosticSummary())
                }
                DeviButton {
                    text: "Open Logs Folder"
                    onClicked: appVM.openLogsFolder()
                }
            }
        }

        Item { height: 24 }
    }
}
