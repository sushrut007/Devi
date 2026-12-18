import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

ColumnLayout {
    id: root
    spacing: 14

    Item { height: 12 }

    RowLayout {
        Layout.fillWidth: true
        Layout.leftMargin: 28
        Layout.rightMargin: 28
        spacing: 10

        Text {
            text: "Activity & Command History"
            color: theme.ink
            font.pixelSize: 24
            font.weight: Font.DemiBold
            Layout.fillWidth: true
        }

        DeviButton {
            text: "Clear All"
            variant: "danger"
            enabled: appVM.historyItems.length > 0
            onClicked: appVM.clearHistory()
        }
    }

    RowLayout {
        Layout.fillWidth: true
        Layout.leftMargin: 28
        Layout.rightMargin: 28
        spacing: 8

        TextField {
            Layout.fillWidth: true
            placeholderText: "Search commands, transcripts, or responses..."
            placeholderTextColor: theme.muted
            color: theme.ink
            text: appVM.historySearch
            onTextChanged: appVM.historySearch = text
            background: Rectangle { color: theme.surface; border.color: theme.line; radius: 10 }
        }

        Repeater {
            model: [
                { label: "All", key: "all" },
                { label: "Dictation", key: "dictation" },
                { label: "AI", key: "ai_command" },
                { label: "Automation", key: "automation" },
                { label: "Errors", key: "error" }
            ]
            delegate: DeviButton {
                required property var modelData
                text: modelData.label
                variant: appVM.historyFilter === modelData.key ? "primary" : "secondary"
                implicitHeight: 34
                onClicked: appVM.historyFilter = modelData.key
            }
        }
    }

    // Empty state
    Item {
        visible: appVM.historyItems.length === 0
        Layout.fillWidth: true
        Layout.fillHeight: true

        ColumnLayout {
            anchors.centerIn: parent
            spacing: 8
            DeviIcon { name: "clock"; size: 36; tint: theme.muted; Layout.alignment: Qt.AlignHCenter }
            Text { text: "No activity recorded yet"; color: theme.ink; font.pixelSize: 16; font.weight: Font.Medium; Layout.alignment: Qt.AlignHCenter }
            Text { text: "Voice dictations, AI commands, and desktop actions appear here."; color: theme.muted; font.pixelSize: 13; Layout.alignment: Qt.AlignHCenter }
        }
    }

    ListView {
        visible: appVM.historyItems.length > 0
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.leftMargin: 28
        Layout.rightMargin: 28
        Layout.bottomMargin: 20
        spacing: 10
        clip: true
        model: appVM.historyItems

        delegate: Rectangle {
            required property var modelData
            width: ListView.view.width
            implicitHeight: itemCol.implicitHeight + 24
            radius: 12
            color: theme.surface
            border.color: theme.line

            ColumnLayout {
                id: itemCol
                anchors { left: parent.left; right: parent.right; top: parent.top; margins: 12 }
                spacing: 6

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    StatusBadge {
                        label: modelData.kind
                        dotColor: modelData.status === "ok" ? theme.good : (modelData.status === "denied" ? theme.warn : theme.danger)
                    }
                    Text { text: modelData.timestamp; color: theme.muted; font.pixelSize: 12 }
                    Item { Layout.fillWidth: true }
                    DeviButton {
                        text: "Copy"
                        variant: "ghost"
                        implicitHeight: 26
                        onClicked: appVM.copyToClipboard(modelData.outputText.length > 0 ? modelData.outputText : modelData.inputText)
                    }
                    DeviButton {
                        text: "Delete"
                        variant: "ghost"
                        implicitHeight: 26
                        onClicked: appVM.deleteHistoryItem(modelData.id)
                    }
                }

                Text {
                    text: modelData.inputText
                    color: theme.ink
                    font.pixelSize: 14
                    font.weight: Font.Medium
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
                Text {
                    visible: modelData.outputText.length > 0
                    text: modelData.outputText
                    color: theme.muted
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
            }
        }
    }
}
