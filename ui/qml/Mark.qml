import QtQuick

// One ball on a scoreboard: a dot still to come, a small cross for a miss, a full ball for a basket.
Item {
    id: mark
    property string is: "."     // . to come, o in the air, 0 a miss, 1 in, 2 clean
    property color color: "white"
    property bool gold: false
    property real size: 11
    property real time: 0
    readonly property bool good: is === "1" || is === "2"
    readonly property color paint: gold ? "#ffcf4d" : color
    width: size
    height: size

    Rectangle {
        // a clean one has a white ring
        visible: mark.is === "2"
        anchors.centerIn: parent
        width: mark.size + 4
        height: width
        radius: width / 2
        color: "transparent"
        border.color: "white"
        border.width: 1.5
        antialiasing: true
    }

    Rectangle {
        visible: mark.is !== "0"
        anchors.centerIn: parent
        width: mark.good
            ? mark.size
            : mark.is === "o"
            ? mark.size * (0.56 + 0.12 * Math.sin(mark.time * 11))
            : mark.size * 0.4
        height: width
        radius: width / 2
        antialiasing: true
        color: mark.good ? mark.paint : mark.is === "o" ? "white" : mark.gold ? "#d0ffcf4d" : "#60ffffff"
        border.color: Qt.lighter(mark.paint, 1.4)
        border.width: mark.good ? 1 : 0
    }

    Rectangle {
        // the light on it
        visible: mark.good
        x: mark.size * 0.24
        y: mark.size * 0.18
        width: mark.size * 0.28
        height: width
        radius: width / 2
        color: "#c0ffffff"
        antialiasing: true
    }

    Repeater {
        model: mark.is === "0" ? 2 : 0

        Rectangle {
            required property int index
            anchors.centerIn: parent
            width: mark.size * 0.92
            height: Math.max(1.5, mark.size * 0.16)
            radius: height / 2
            rotation: index ? 45 : -45
            color: mark.gold ? "#a08a50" : "#9292a4"
            antialiasing: true
        }
    }

    onGoodChanged: if (good)
        hop.restart()

    NumberAnimation {
        id: hop
        target: mark
        property: "scale"
        from: 1.9
        to: 1
        duration: 320
        easing.type: Easing.OutBack
    }
}
