import QtQuick
import QtQuick.Layouts
import Logos.Controls

// The end of a game with others or against bots: who has won, everybody's points, and on to the next game or back to
// the start page. `next` is "next" of the core's frame (play.cpp).
Box {
    id: e
    property string title: ""
    property var roster: []
    property var columns: ["Points", "Wins"]
    property var tints: []
    property var next: null
    property bool tight: false
    readonly property bool asked: next !== null && next.asked
    readonly property string waits: next === null ? "" : roster.filter(function (p) {
        return !p.me && e.next.waits.indexOf(p.id) >= 0;
    }).map(function (p) {
        return p.name;
    }).join(", ")
    signal again
    signal leave

    function begin() {
        (e.asked ? out : on).forceActiveFocus();
    }

    width: Math.min(560, parent ? parent.width - 24 : 560)
    height: all.implicitHeight + 32
    radius: 16
    fill: Qt.rgba(dark.r, dark.g, dark.b, 1)

    MouseArea {
        anchors.fill: parent
    }

    component Cell: Text {
        horizontalAlignment: Text.AlignRight
        textFormat: Text.PlainText
        color: "#a8a8b8"
        font.pixelSize: 13
    }

    ColumnLayout {
        id: all
        x: 20
        y: 16
        width: parent.width - 40
        spacing: 4

        Text {
            Layout.fillWidth: true
            elide: Text.ElideRight
            textFormat: Text.PlainText
            text: e.title
            color: "white"
            font.pixelSize: 22
            font.bold: true
        }

        Row {
            Layout.fillWidth: true

            Cell {
                width: all.width - 204
                leftPadding: 8
                horizontalAlignment: Text.AlignLeft
                text: "Player"
                font.pixelSize: 12
            }

            Repeater {
                model: [e.columns[0], e.columns[1], "Ping"]

                Cell {
                    required property string modelData
                    width: 64
                    text: modelData
                    font.pixelSize: 12
                }
            }
        }

        Repeater {
            model: e.roster

            Rectangle {
                id: line
                required property var modelData
                Layout.fillWidth: true
                implicitHeight: e.tight ? 26 : 30
                radius: 6
                color: modelData.me ? "#26ffffff" : "transparent"

                Rectangle {
                    x: 8
                    anchors.verticalCenter: parent.verticalCenter
                    width: 12
                    height: 12
                    radius: 3
                    color: e.tints[line.modelData.id]
                }

                Row {
                    x: 28
                    anchors.verticalCenter: parent.verticalCenter

                    Cell {
                        width: line.width - 28 - 204
                        horizontalAlignment: Text.AlignLeft
                        elide: Text.ElideRight
                        text: line.modelData.name + (line.modelData.me ? " (you)" : "")
                        color: "white"
                        font.pixelSize: 14
                    }

                    Cell {
                        width: 64
                        text: line.modelData.score
                        color: "white"
                        font.pixelSize: 14
                        font.bold: true
                    }

                    Cell {
                        width: 64
                        text: line.modelData.deaths
                        font.pixelSize: 14
                    }

                    Cell {
                        width: 64
                        text: line.modelData.bot ? "bot" : line.modelData.ping > 0 ? line.modelData.ping : "–"
                    }
                }
            }
        }

        Text {
            // several people: nobody has to wait for ever
            visible: e.next !== null && e.next.left >= 0
            Layout.fillWidth: true
            Layout.topMargin: 6
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            textFormat: Text.PlainText
            text: !visible
                ? ""
                : (e.asked && e.waits !== "" ? "Waiting for " + e.waits + ". " : "") + "Next game in "
                    + Math.ceil(e.next.left / 1000) + " s" + (e.asked ? "" : ", or as soon as everybody wants it")
            color: "#d8d8e0"
            font.pixelSize: 13
            font.features: {
                "tnum": 1
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: 8
            spacing: 8

            LogosButton {
                id: on
                enabled: !e.asked
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                text: "Play again"
                variant: LogosButton.Variant.Primary
                onClicked: e.again()
            }

            LogosButton {
                id: out
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                text: "Menu"
                onClicked: e.leave()
            }
        }
    }
}
