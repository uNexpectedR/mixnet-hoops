import QtQuick
import QtQuick.Layouts
import Logos.Controls

// How a ranked game went, and what to do with it. `r` is "ranked" of the core's frame (ranked_play.h), `tally` this
// player's row of its "tally". Nothing is sent before "Post score" is pressed.
Box {
    id: b
    property var r: null
    property var tally: [0, 0, 0, 0]
    property string name: ""        // the one that is posted
    property bool newBest: false
    property bool tight: false
    property bool sending: false
    property string trouble: ""
    readonly property bool can: r !== null && r.ok === true && r.counts && !r.posted
    signal post
    signal again
    signal scores
    signal leave

    function begin() {
        once.forceActiveFocus();
    }

    function seconds(ms) {
        return (ms / 1000).toFixed(2) + " s";
    }

    width: Math.min(500, parent ? parent.width - 24 : 500)
    height: all.implicitHeight + 40
    radius: 16
    fill: Qt.rgba(dark.r, dark.g, dark.b, 1)

    MouseArea {
        anchors.fill: parent
    }

    ColumnLayout {
        id: all
        x: 20
        y: 20
        width: parent.width - 40
        spacing: 12

        Text {
            Layout.alignment: Qt.AlignHCenter
            text: b.r ? b.r.points + (b.r.points === 1 ? " point" : " points") : ""
            color: "white"
            font.pixelSize: b.tight ? 38 : 48
            font.weight: Font.Black
            font.italic: true
        }

        Text {
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: -10
            text: b.r ? "in " + b.seconds(b.r.ms) : ""
            color: "#d8d8e0"
            font.pixelSize: 17
            font.bold: true
        }

        Rectangle {
            visible: b.newBest
            Layout.alignment: Qt.AlignHCenter
            implicitWidth: best.implicitWidth + 28
            implicitHeight: 30
            radius: 15
            color: "#8a5a00"
            border.color: "#ffcf4d"
            border.width: 2

            Text {
                id: best
                anchors.centerIn: parent
                text: "Your best ranked game yet"
                color: "white"
                font.pixelSize: 14
                font.bold: true
            }
        }

        Row {
            Layout.alignment: Qt.AlignHCenter
            spacing: 8

            Repeater {
                model: [[b.tally[0] + " of 15", "in"], [b.tally[1], "clean"], [b.tally[3] + " of 5", "gold"],
                    [b.tally[2], "in a row"]]

                Fact {
                    required property var modelData
                    value: modelData[0]
                    what: modelData[1]
                    tight: b.tight
                    tone: b.tone
                }
            }
        }

        Text {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            textFormat: Text.PlainText
            lineHeight: 1.15
            color: b.trouble !== "" ? "#ffb0a0" : "#d8d8e0"
            font.pixelSize: 13
            text: !b.r
                ? ""
                : b.trouble !== ""
                ? b.trouble
                : b.r.posted
                ? "Posted. It goes out as soon as Logos Delivery is connected: the leaderboard shows whether it is."
                : !b.r.counts
                ? "This game started without a connection to the internet, so nobody else can check it. It stays off "
                    + "the leaderboard."
                : b.r.points === 0
                ? "The leaderboard starts at one basket."
                : !b.r.ok
                ? "This game can't go on the leaderboard: " + (b.r.error || "the check failed") + "."
                : "Posting sends your score, the name “" + b.name + "” and the recording of your throws to everybody. "
                    + "It can't be taken back."
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            LogosButton {
                visible: b.can
                enabled: !b.sending
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                text: b.sending ? "Posting…" : "Post score"
                variant: LogosButton.Variant.Primary
                onClicked: b.post()
            }

            LogosButton {
                id: once
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                text: "Play again"
                variant: b.can ? LogosButton.Variant.Secondary : LogosButton.Variant.Primary
                onClicked: b.again()
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            LogosButton {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                text: "Leaderboard"
                onClicked: b.scores()
            }

            LogosButton {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                text: "Menu"
                onClicked: b.leave()
            }
        }
    }
}
