import QtQuick

Row {
    id: wave
    property bool active: false
    property double level: 0.0
    property color barColor: active ? theme.good : theme.accent
    property int barCount: 9
    property int maxBarHeight: 42

    spacing: 5
    height: maxBarHeight

    Repeater {
        model: wave.barCount
        delegate: Rectangle {
            required property int index
            width: 5
            radius: 3
            color: wave.barColor
            anchors.verticalCenter: parent.verticalCenter
            height: {
                const centerDist = Math.abs(index - (wave.barCount - 1) / 2.0) / ((wave.barCount - 1) / 2.0)
                const base = 10 + (1.0 - centerDist) * 14
                if (!wave.active) return base
                const boost = Math.max(0.15, wave.level) * (wave.maxBarHeight - 10) * (1.0 - centerDist * 0.45)
                return Math.min(wave.maxBarHeight, Math.max(8, base + boost))
            }
            Behavior on height { NumberAnimation { duration: 90 } }
        }
    }
}
