import QtQuick

// The scoreboard in the corner: the teams' points if there are teams, a line for each player, a note.
Box {
    id: board
    property var teams: []      // [{name, points, color}]
    property string note: ""
    property bool low: false
    default property alias lines: lines_.data
    readonly property real inner: Math.max(lines_.width, teams.length ? 173 : 0)
    width: inner + 16
    height: all.height + 16
    radius: 14

    Column {
        id: all
        x: 8
        y: 8
        spacing: board.low ? 3 : 6

        Row {
            visible: board.teams.length > 0
            spacing: 6

            Repeater {
                model: board.teams.length

                Rectangle {
                    required property int index
                    readonly property var is: board.teams[index] || ({
                            name: "",
                            points: 0,
                            color: "white"
                        })
                    readonly property color tint: is.color
                    width: (board.inner - 6) / 2
                    height: board.low ? 24 : 32
                    radius: 8
                    color: Qt.rgba(tint.r, tint.g, tint.b, 0.34)
                    border.color: Qt.rgba(tint.r, tint.g, tint.b, 0.8)

                    Text {
                        x: 11
                        anchors.verticalCenter: parent.verticalCenter
                        text: parent.is.name
                        color: "white"
                        font.pixelSize: 15
                        font.weight: Font.Black
                        font.italic: true
                    }

                    Text {
                        anchors.right: parent.right
                        anchors.rightMargin: 11
                        anchors.verticalCenter: parent.verticalCenter
                        text: parent.is.points
                        color: "white"
                        font.pixelSize: board.low ? 17 : 21
                        font.weight: Font.Black
                        font.features: {
                            "tnum": 1
                        }
                    }
                }
            }
        }

        Column {
            id: lines_
            spacing: board.low ? 2 : 4
        }

        Text {
            visible: text !== ""
            x: 5
            width: board.inner - 10
            wrapMode: Text.Wrap
            text: board.note
            color: "#c4c4d0"
            font.pixelSize: 12
        }
    }
}
