import QtQuick

Rectangle {
    id: badge
    property string label: ""
    property color dotColor: theme.good

    implicitWidth: row.implicitWidth + 20
    implicitHeight: 28
    radius: 14
    color: theme.surface
    border.color: theme.line
    border.width: 1

    Row {
        id: row
        anchors.centerIn: parent
        spacing: 7

        Rectangle {
            width: 8
            height: 8
            radius: 4
            color: badge.dotColor
            anchors.verticalCenter: parent.verticalCenter
        }
        Text {
            text: badge.label
            color: theme.ink
            font.pixelSize: 12
            font.weight: Font.Medium
            anchors.verticalCenter: parent.verticalCenter
        }
    }
}
