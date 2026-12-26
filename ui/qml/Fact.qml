import QtQuick

// A number of a finished game, and what it counts.
Box {
    property string value: ""
    property string what: ""
    property bool tight: false
    width: tight ? 76 : 92
    height: 54
    radius: 8

    Column {
        anchors.centerIn: parent

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: value
            color: "white"
            font.pixelSize: 19
            font.bold: true
        }

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: what
            color: "#c8c8d2"
            font.pixelSize: 12
        }
    }
}
