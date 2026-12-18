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
        Text { text: "Application Preferences"; color: theme.ink; font.pixelSize: 24; font.weight: Font.DemiBold }

        SectionCard {
            Layout.fillWidth: true
            title: "Appearance"
            RowLayout {
                Layout.fillWidth: true
                Text { text: "Theme"; color: theme.ink; Layout.fillWidth: true }
                ComboBox {
                    model: ["Follow Windows System Theme", "Light", "Dark"]
                    currentIndex: theme.themeMode
                    onActivated: theme.themeMode = currentIndex
                }
            }
        }

        SectionCard {
            Layout.fillWidth: true
            title: "Startup & Window Behavior"
            RowLayout {
                Layout.fillWidth: true
                Text { text: "Launch Devi automatically when Windows starts"; color: theme.ink; Layout.fillWidth: true }
                DeviSwitch { checked: appVM.launchOnStartup; onToggled: appVM.launchOnStartup = checked }
            }
            RowLayout {
                Layout.fillWidth: true
                Text { text: "Start minimized to System Tray"; color: theme.ink; Layout.fillWidth: true }
                DeviSwitch { checked: appVM.startMinimizedToTray; onToggled: appVM.startMinimizedToTray = checked }
            }
            RowLayout {
                Layout.fillWidth: true
                Text { text: "Auto-hide Floating Assistant when idle"; color: theme.ink; Layout.fillWidth: true }
                DeviSwitch { checked: appVM.floatingBarAutoHide; onToggled: appVM.floatingBarAutoHide = checked }
            }
            RowLayout {
                Layout.fillWidth: true
                Text { text: "Show First-Run Setup Wizard"; color: theme.ink; Layout.fillWidth: true }
                DeviButton { text: "Open Wizard"; onClicked: appVM.showWizard = true }
            }
        }

        SectionCard {
            Layout.fillWidth: true
            title: "Networking & Diagnostics"
            RowLayout {
                Layout.fillWidth: true
                Text { text: "AI Request Timeout (" + appVM.aiTimeoutSeconds + "s)"; color: theme.ink; Layout.fillWidth: true }
                Slider {
                    from: 10; to: 120; stepSize: 5
                    value: appVM.aiTimeoutSeconds
                    onMoved: appVM.aiTimeoutSeconds = value
                }
            }
            RowLayout {
                Layout.fillWidth: true
                Text { text: "Log Verbosity"; color: theme.ink; Layout.fillWidth: true }
                ComboBox {
                    model: ["Debug", "Info", "Warning", "Error"]
                    currentIndex: appVM.logLevel
                    onActivated: appVM.logLevel = currentIndex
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
