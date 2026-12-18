import QtQuick
import QtQuick.Layouts

Rectangle {
    id: card
    default property alias content: bodyCol.data
    property string title: ""
    property string subtitle: ""

    color: theme.surface
    border.color: theme.line
    border.width: 1
    radius: 14
    implicitHeight: bodyCol.implicitHeight + 36

    ColumnLayout {
        id: bodyCol
        anchors {
            left: parent.left
            right: parent.right
            top: parent.top
            margins: 18
        }
        spacing: 10

        ColumnLayout {
            visible: card.title.length > 0 || card.subtitle.length > 0
            spacing: 2
            Layout.fillWidth: true

            Text {
                visible: card.title.length > 0
                text: card.title
                color: theme.ink
                font.pixelSize: 15
                font.weight: Font.DemiBold
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
            Text {
                visible: card.subtitle.length > 0
                text: card.subtitle
                color: theme.muted
                font.pixelSize: 13
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
        }
    }
}
