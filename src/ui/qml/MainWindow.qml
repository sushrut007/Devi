import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "components"
import "pages"
import "overlays"

ApplicationWindow {
    id: root
    width: 1120
    height: 740
    minimumWidth: 820
    minimumHeight: 560
    visible: true
    title: "Devi"
    color: theme.bg

    onClosing: function(close) {
        if (!appVM.quitting) {
            close.accepted = false
            root.hide()
        }
    }

    // Toast auto-hide timer
    Timer {
        id: toastTimer
        interval: 3800
        onTriggered: toastBanner.visible = false
    }

    Connections {
        target: appVM
        function onToastChanged() {
            if (appVM.toastMessage.length > 0) {
                toastBanner.visible = true
                toastTimer.restart()
            }
        }
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        // Left Navigation Rail
        Rectangle {
            Layout.fillHeight: true
            Layout.preferredWidth: 226
            color: theme.rail

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 14
                spacing: 4

                // Brand Header
                RowLayout {
                    Layout.fillWidth: true
                    Layout.leftMargin: 6
                    Layout.bottomMargin: 16
                    spacing: 10
                    Image {
                        source: "qrc:/icons/devi.svg"
                        width: 28; height: 28
                        sourceSize.width: 56; sourceSize.height: 56
                    }
                    Text {
                        text: "Devi"
                        color: theme.ink
                        font.pixelSize: 20
                        font.weight: Font.Bold
                    }
                }

                // Nav Items
                Repeater {
                    model: [
                        { id: "dashboard",   label: "Dashboard",   icon: "home" },
                        { id: "connections", label: "Connections", icon: "link" },
                        { id: "voice",       label: "Voice & Wake",icon: "mic" },
                        { id: "models",      label: "Speech Models",icon: "layers" },
                        { id: "automation",  label: "Automation",  icon: "cpu" },
                        { id: "privacy",     label: "Privacy",     icon: "shield" },
                        { id: "language",    label: "Languages",   icon: "globe" },
                        { id: "history",     label: "Activity",    icon: "clock" },
                        { id: "preferences", label: "Preferences", icon: "settings" },
                        { id: "about",       label: "About Devi",  icon: "info" }
                    ]
                    delegate: Rectangle {
                        required property var modelData
                        readonly property bool selected: appVM.currentPage === modelData.id
                            || (modelData.id === "connections" && appVM.currentPage === "provider_config")

                        Layout.fillWidth: true
                        height: 38
                        radius: 10
                        color: selected ? theme.hover : (navMouse.containsMouse ? Qt.rgba(theme.ink.r, theme.ink.g, theme.ink.b, 0.05) : "transparent")

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 10
                            anchors.rightMargin: 10
                            spacing: 10
                            DeviIcon {
                                name: modelData.icon
                                size: 17
                                tint: selected ? theme.accent : theme.muted
                            }
                            Text {
                                text: modelData.label
                                color: selected ? theme.ink : theme.muted
                                font.pixelSize: 13
                                font.weight: selected ? Font.DemiBold : Font.Normal
                                Layout.fillWidth: true
                            }
                        }

                        MouseArea {
                            id: navMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: appVM.currentPage = modelData.id
                        }
                    }
                }

                Item { Layout.fillHeight: true }

                DeviButton {
                    Layout.fillWidth: true
                    iconName: "float"
                    text: appVM.floatingVisible ? "Hide Floating Bar" : "Show Floating Bar"
                    onClicked: appVM.floatingVisible = !appVM.floatingVisible
                }

                // 3-way Theme Selector (Auto / Light / Dark)
                Rectangle {
                    Layout.fillWidth: true
                    Layout.topMargin: 8
                    height: 34
                    radius: 10
                    color: theme.hover

                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 3
                        spacing: 2
                        Repeater {
                            model: [
                                { label: "Auto", mode: 0 },
                                { label: "Light", mode: 1 },
                                { label: "Dark", mode: 2 }
                            ]
                            delegate: Rectangle {
                                required property var modelData
                                readonly property bool active: theme.themeMode === modelData.mode
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                radius: 7
                                color: active ? theme.surfaceElevated : "transparent"

                                Text {
                                    anchors.centerIn: parent
                                    text: modelData.label
                                    color: active ? theme.ink : theme.muted
                                    font.pixelSize: 12
                                    font.weight: active ? Font.DemiBold : Font.Normal
                                }
                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: theme.themeMode = modelData.mode
                                }
                            }
                        }
                    }
                }
            }

            // Right rail divider
            Rectangle {
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                width: 1
                color: theme.line
            }
        }

        // Main Workspace Area
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            // Top Header
            Rectangle {
                Layout.fillWidth: true
                height: 54
                color: theme.bg

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 24
                    anchors.rightMargin: 24
                    spacing: 10

                    StatusBadge {
                        label: appVM.activeProviderName
                        dotColor: appVM.connectionStatus === "Connected" ? theme.good : theme.accent
                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: appVM.currentPage = "connections"
                        }
                    }

                    StatusBadge {
                        label: appVM.voiceMode === 0 ? "Dictation Mode" : "AI Command Mode"
                        dotColor: theme.accent
                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: appVM.voiceMode = (appVM.voiceMode === 0 ? 1 : 0)
                        }
                    }

                    Item { Layout.fillWidth: true }

                    StatusBadge {
                        label: appVM.screenAccessPaused ? "Screen Paused" : (appVM.screenAwarenessEnabled ? "Screen Ready" : "Screen Off")
                        dotColor: appVM.screenAccessPaused ? theme.warn : (appVM.screenAwarenessEnabled ? theme.good : theme.muted)
                    }

                    DeviButton {
                        iconName: "stop"
                        text: "Stop"
                        variant: appVM.isBusy ? "danger" : "secondary"
                        implicitHeight: 30
                        onClicked: appVM.stopCurrentOperation()
                    }
                }

                Rectangle {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.bottom: parent.bottom
                    height: 1
                    color: theme.line
                }
            }

            // Active Voice Session Banner (Screen 13)
            VoiceSessionOverlay {
                Layout.fillWidth: true
                Layout.margins: 16
                Layout.bottomMargin: 0
            }

            // Page Stack
            Loader {
                id: pageLoader
                Layout.fillWidth: true
                Layout.fillHeight: true
                source: {
                    switch (appVM.currentPage) {
                    case "dashboard":       return "pages/DashboardPage.qml"
                    case "connections":     return "pages/ConnectionsPage.qml"
                    case "provider_config": return "pages/ProviderConfigPage.qml"
                    case "voice":           return "pages/VoiceSettingsPage.qml"
                    case "automation":      return "pages/AutomationSettingsPage.qml"
                    case "privacy":         return "pages/PrivacyPage.qml"
                    case "language":        return "pages/LanguagePage.qml"
                    case "models":          return "pages/ModelsPage.qml"
                    case "preferences":     return "pages/PreferencesPage.qml"
                    case "history":         return "pages/HistoryPage.qml"
                    case "about":           return "pages/AboutPage.qml"
                    default:                return "pages/DashboardPage.qml"
                    }
                }
            }
        }
    }

    // Toast Notification
    Rectangle {
        id: toastBanner
        visible: false
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 20
        width: Math.min(parent.width - 40, toastTxt.implicitWidth + 36)
        height: 40
        radius: 20
        color: appVM.toastIsError ? theme.danger : theme.ink
        z: 100

        Text {
            id: toastTxt
            anchors.centerIn: parent
            text: appVM.toastMessage
            color: appVM.toastIsError ? "#FFFFFF" : theme.bg
            font.pixelSize: 13
            font.weight: Font.Medium
        }
    }

    // Screen 11: First-Run Setup Wizard
    SetupWizardDialog {}

    // Screen 15: Automation Approval Interface
    AutomationApprovalDialog {}

    // Screen 12: Floating Assistant Interface
    FloatingAssistantWindow {}
}
