import QtQuick
import QtQuick.Controls

Switch {
    id: sw
    implicitWidth: 46
    implicitHeight: 26

    indicator: Rectangle {
        implicitWidth: 46
        implicitHeight: 26
        radius: 13
        anchors.verticalCenter: parent.verticalCenter
        color: sw.checked ? theme.accent : theme.hover
        border.color: sw.checked ? theme.accent : theme.line
        border.width: 1

        Behavior on color { ColorAnimation { duration: 140 } }

        Rectangle {
            x: sw.checked ? parent.width - width - 3 : 3
            width: 20
            height: 20
            radius: 10
            anchors.verticalCenter: parent.verticalCenter
            color: "#FFFFFF"
            Behavior on x { NumberAnimation { duration: 140; easing.type: Easing.OutCubic } }
        }
    }
}
