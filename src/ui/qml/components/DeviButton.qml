import QtQuick
import QtQuick.Controls

Button {
    id: btn
    property string variant: "secondary" // "primary", "secondary", "danger", "ghost"
    property string iconName: ""

    implicitHeight: 36
    leftPadding: 14
    rightPadding: 14

    contentItem: Row {
        spacing: 7
        anchors.centerIn: parent
        DeviIcon {
            visible: btn.iconName.length > 0
            name: btn.iconName
            size: 15
            anchors.verticalCenter: parent.verticalCenter
            tint: !btn.enabled ? theme.muted : ((btn.variant === "primary" || btn.variant === "danger") ? "#FFFFFF" : theme.ink)
        }
        Text {
            text: btn.text
            anchors.verticalCenter: parent.verticalCenter
            font.pixelSize: 13
            font.weight: Font.Medium
            color: !btn.enabled ? theme.muted : ((btn.variant === "primary" || btn.variant === "danger") ? "#FFFFFF" : theme.ink)
        }
    }

    background: Rectangle {
        radius: 10
        color: {
            if (!btn.enabled) return theme.hover
            if (btn.variant === "primary") return btn.hovered ? Qt.darker(theme.accent, 1.12) : theme.accent
            if (btn.variant === "danger") return btn.hovered ? Qt.darker(theme.danger, 1.12) : theme.danger
            if (btn.variant === "ghost") return btn.hovered ? theme.hover : "transparent"
            return btn.hovered ? theme.hover : theme.surfaceElevated
        }
        border.width: (btn.variant === "secondary") ? 1 : 0
        border.color: theme.line
        opacity: btn.enabled ? 1.0 : 0.55

        Behavior on color { ColorAnimation { duration: 130 } }
    }
}
