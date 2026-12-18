import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

Dialog {
    id: dlg
    modal: true
    anchors.centerIn: Overlay.overlay
    width: Math.min(parent ? parent.width - 48 : 520, 520)
    visible: appVM.approvalPending
    closePolicy: Popup.NoAutoClose

    background: Rectangle {
        color: theme.surfaceElevated
        border.color: theme.warn
        border.width: 2
        radius: 16
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 20
        spacing: 12

        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            DeviIcon { name: "warning"; size: 22; tint: theme.warn }
            Text {
                text: appVM.approvalTitle.length > 0 ? appVM.approvalTitle : "Confirm Automation Action"
                color: theme.ink
                font.pixelSize: 17
                font.weight: Font.DemiBold
                Layout.fillWidth: true
            }
            StatusBadge {
                label: appVM.approvalRisk
                dotColor: appVM.approvalRisk === "HIGH" ? theme.danger : theme.warn
            }
        }

        SectionCard {
            Layout.fillWidth: true
            Text { text: "Action: " + appVM.approvalActionType; color: theme.ink; font.weight: Font.Medium }
            Text { text: "Target: " + appVM.approvalTarget; color: theme.muted; wrapMode: Text.WordWrap; Layout.fillWidth: true }
            Text {
                visible: appVM.approvalParams.length > 0
                text: "Parameters: " + appVM.approvalParams
                color: theme.muted
                font.family: "Consolas"
                font.pixelSize: 12
                wrapMode: Text.WrapAnywhere
                Layout.fillWidth: true
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 10
            Item { Layout.fillWidth: true }
            DeviButton {
                text: "Deny & Cancel"
                variant: "danger"
                onClicked: appVM.denyPendingAction()
            }
            DeviButton {
                text: "Approve Once"
                variant: "primary"
                onClicked: appVM.approvePendingAction()
            }
        }
    }
}
