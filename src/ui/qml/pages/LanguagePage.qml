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
        Text { text: "Language Settings"; color: theme.ink; font.pixelSize: 24; font.weight: Font.DemiBold }

        SectionCard {
            Layout.fillWidth: true
            title: "Speech & Dictation Languages"
            subtitle: "English, Hindi, and Hinglish are supported locally by Vanni's multilingual Whisper models."

            RowLayout {
                Layout.fillWidth: true
                Text { text: "Speech Recognition Language"; color: theme.ink; Layout.fillWidth: true }
                ComboBox {
                    model: [
                        { label: "Auto (English / Hindi / Hinglish)", code: "auto" },
                        { label: "English (en)", code: "en" },
                        { label: "Hindi (hi)", code: "hi" }
                    ]
                    textRole: "label"
                    currentIndex: appVM.speechLanguage === "en" ? 1 : (appVM.speechLanguage === "hi" ? 2 : 0)
                    onActivated: appVM.speechLanguage = model[currentIndex].code
                }
            }

            RowLayout {
                Layout.fillWidth: true
                Text { text: "Preferred AI Response Language"; color: theme.ink; Layout.fillWidth: true }
                ComboBox {
                    model: [
                        { label: "English", code: "en" },
                        { label: "Hinglish (Romanized Hindi + English)", code: "hinglish" },
                        { label: "Hindi (Devanagari)", code: "hi" }
                    ]
                    textRole: "label"
                    currentIndex: appVM.responseLanguage === "hinglish" ? 1 : (appVM.responseLanguage === "hi" ? 2 : 0)
                    onActivated: appVM.responseLanguage = model[currentIndex].code
                }
            }

            RowLayout {
                Layout.fillWidth: true
                Text { text: "Use Unicode keystroke typing fallback when clipboard paste is blocked"; color: theme.ink; Layout.fillWidth: true }
                DeviSwitch { checked: appVM.keystrokeFallback; onToggled: appVM.keystrokeFallback = checked }
            }
        }

        Item { height: 24 }
    }
}
