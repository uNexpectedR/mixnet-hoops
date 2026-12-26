import QtQuick

// One player on a scoreboard: their colour, their name, what the game puts in the middle, and their points.
Rectangle {
    id: line
    property string name: ""
    property color tint: "white"
    property int points: 0
    property bool me: false
    property bool best: false       // nobody has more
    property bool up: false         // it is their turn
    property bool tight: false
    property bool low: false
    property string streak: ""
    property int streakRoom: 0
    default property alias middle: middle_.data
    width: 12 + name_.width + middle_.width + (middle_.width ? 12 : 0) + streakRoom + chip.width + 6
    height: low ? 23 : 30
    radius: 8
    color: up ? "#38ffcf4d" : me ? Qt.rgba(tint.r, tint.g, tint.b, 0.20) : "#0effffff"

    Rectangle {
        x: 3
        anchors.verticalCenter: parent.verticalCenter
        width: 4
        height: parent.height - 10
        radius: 2
        color: line.tint
    }

    Item {
        id: name_
        x: 13
        width: line.tight ? 58 : 112
        height: parent.height

        Text {
            id: who
            anchors.verticalCenter: parent.verticalCenter
            width: Math.min(implicitWidth, parent.width - (you.visible ? you.width + 5 : 0) - 4)
            elide: Text.ElideRight
            textFormat: Text.PlainText
            text: line.name
            color: line.up ? "#ffdf80" : "white"
            font.pixelSize: line.tight ? 13 : 15
            font.bold: line.me || line.up
        }

        Text {
            id: you
            visible: line.me && !line.tight
            anchors.left: who.right
            anchors.leftMargin: 5
            anchors.baseline: who.baseline
            text: "you"
            color: "#c0c0cc"
            font.pixelSize: 11
        }
    }

    Row {
        id: middle_
        anchors.left: name_.right
        anchors.verticalCenter: parent.verticalCenter
        spacing: line.tight ? 2 : 4
    }

    Text {
        anchors.right: chip.left
        anchors.rightMargin: 6
        anchors.verticalCenter: parent.verticalCenter
        text: line.streak
        color: "#ff9a3d"
        font.pixelSize: 14
        font.bold: true
    }

    Rectangle {
        id: chip
        anchors.right: parent.right
        anchors.rightMargin: 4
        anchors.verticalCenter: parent.verticalCenter
        width: line.tight ? 32 : 42
        height: parent.height - 7
        radius: 6
        color: line.best ? "#ffcf4d" : "#22ffffff"

        Text {
            anchors.centerIn: parent
            text: line.points
            color: line.best ? "#241a04" : "white"
            font.pixelSize: line.low || line.tight ? 15 : 18
            font.weight: Font.Black
            font.features: {
                "tnum": 1
            }
        }
    }

    onPointsChanged: pop.restart()

    NumberAnimation {
        id: pop
        target: chip
        property: "scale"
        from: 1.3
        to: 1
        duration: 260
        easing.type: Easing.OutCubic
    }
}
