import QtQuick

// The wind: leaves that go past, and a box that says how strong it is and which way.
Item {
    id: w
    property int wind: 0            // -3 to 3
    property real blown: 0          // how far it has carried them
    property real time: 0
    property bool leaves: true
    property bool shown: false
    property bool tight: false
    property alias boxX: gust.x
    property alias boxY: gust.y
    readonly property alias boxWidth: gust.width
    readonly property alias boxHeight: gust.height

    Repeater {
        model: w.leaves && Math.abs(w.blown) > 0 ? 14 : 0

        Rectangle {
            required property int index
            readonly property real k: Math.min(1, Math.abs(w.wind) / 2)
            readonly property real s: 0.55 + index * 0.618 % 0.75
            readonly property real u: ((index * 0.381966 + w.blown * 0.24 * s) % 1 + 1) % 1
            visible: opacity > 0.01
            opacity: k * 0.85

            Behavior on opacity {
                NumberAnimation {
                    duration: 500
                }
            }

            x: u * (w.width + 60) - 30
            y: w.height * (0.16 + 0.64 * (index * 0.7548 % 1)) + 26 * Math.sin(w.time * (1.3 + s) + index * 2.1)
                + 14 * Math.sin(u * 17 + index)
            width: 7 + 6 * s
            height: width * (0.30 + 0.45 * Math.abs(Math.sin(w.time * 5 * s + index)))
            radius: height / 2
            rotation: index * 61 + w.time * 190 * s
            color: ["#d9973c", "#b8642a", "#8a9a3a", "#c9b04a"][index % 4]
            antialiasing: true
        }
    }

    Box {
        id: gust
        readonly property int n: Math.abs(w.wind)
        visible: opacity > 0.01
        opacity: w.shown && n > 0 ? 1 : 0

        Behavior on opacity {
            NumberAnimation {
                duration: 160
            }
        }

        width: 154
        height: w.tight ? 46 : 58
        tone: "#46c8ff"
        border.color: "#46c8ff"
        border.width: 2

        Row {
            anchors.centerIn: parent
            spacing: 10
            layoutDirection: w.wind < 0 ? Qt.RightToLeft : Qt.LeftToRight

            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: "Wind"
                color: "white"
                font.pixelSize: 17
                font.bold: true
            }

            Row {
                anchors.verticalCenter: parent.verticalCenter
                spacing: 1
                layoutDirection: w.wind < 0 ? Qt.RightToLeft : Qt.LeftToRight

                Repeater {
                    model: 3

                    Text {
                        required property int index
                        text: w.wind < 0 ? "‹" : "›"
                        color: index < gust.n ? "#7fdcff" : "#38ffffff"
                        font.pixelSize: 36
                        font.weight: Font.Black
                        height: 30
                        verticalAlignment: Text.AlignVCenter
                        width: 19
                        horizontalAlignment: Text.AlignHCenter
                        opacity: index < gust.n ? 0.55 + 0.45 * Math.sin(w.time * 9 - index * 1.1) : 1
                    }
                }
            }
        }
    }
}
