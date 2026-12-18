import QtQuick

Image {
    id: icon
    property string name: "home"
    property color tint: "#FFFFFF"
    property int size: 18

    width: size
    height: size
    sourceSize.width: size * 2
    sourceSize.height: size * 2
    fillMode: Image.PreserveAspectFit
    smooth: true
    source: name.length > 0 ? ("image://deviicon/" + name + "?color=" + encodeURIComponent(tint.toString())) : ""
}
