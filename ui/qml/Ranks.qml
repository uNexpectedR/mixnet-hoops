import QtQuick
import QtQuick.Layouts
import Logos.Controls

// The leaderboard: everybody's best ranked games. The core goes online for it when it is asked the first time, so it is
// asked only while this page is open. `g` is the shell with the game in it (Main.qml).
Rectangle {
    id: k
    property var g: null
    property bool open: false
    property var is: null
    property double askedAt: 0
    property double openedAt: 0
    readonly property bool tight: width < 560
    readonly property var list: is && is.entries ? is.entries : []
    readonly property var mine: is && is.myBest ? is.myBest : null
    readonly property string status: is && is.status ? is.status : "starting"
    readonly property bool online: status === "online"
    // what the connection says about itself, and what to do
    readonly property var net: is && is.net ? is.net : null
    readonly property bool trouble: net !== null && net.light === "red"
    readonly property bool missing: trouble && net.text.indexOf("delivery_module") >= 0

    function show() {
        openedAt = Date.now();
        askedAt = 0;
        open = true;
        forceActiveFocus();
        ask();
    }

    function close() {
        open = false;
        if (g)
            g.forceActiveFocus();
    }

    function ask() {
        if (!g || askedAt > 0 && Date.now() - askedAt < 8000)
            return;
        askedAt = Date.now();
        g.call("command", [JSON.stringify({
                do: "scores"
            })], function (r) {
            k.askedAt = 0;
            if (r && r.entries)
                k.is = r;
        });
    }

    visible: open
    color: "#0e0908"
    Keys.onEscapePressed: close()

    Timer {
        interval: 2000
        repeat: true
        running: k.open
        onTriggered: k.ask()
    }

    Court {
        anchors.fill: parent
        court: k.g ? k.g.place : 0
        time: 1
        still: true
        racks: false
        eye: Qt.vector3d(3.2, 2.3, 14.5)
        target: Qt.vector3d(0, 2.2, 0)
    }

    Rectangle {
        anchors.fill: parent
        color: "#d40a0605"
    }

    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
        onWheel: function (e) {
            e.accepted = true;
        }
    }

    component Line: Rectangle {
        id: line
        property var e: null
        implicitHeight: 40
        radius: 8
        color: e && e.mine ? "#40ff6a26" : "#241a18"
        border.color: e && e.mine ? "#ff6a26" : "#3a2c28"

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 12
            anchors.rightMargin: 14
            spacing: 10

            Text {
                Layout.preferredWidth: 30
                text: line.e ? line.e.rank : ""
                color: line.e && line.e.rank <= 3 ? "#ffcf4d" : "#c2b2aa"
                font.pixelSize: 16
                font.weight: Font.Black
            }

            Text {
                Layout.fillWidth: true
                elide: Text.ElideRight
                textFormat: Text.PlainText
                text: line.e ? line.e.name + (line.e.mine ? "  (you)" : "") : ""
                color: "white"
                font.pixelSize: 15
                font.bold: line.e !== null && line.e.mine === true
            }

            Text {
                Layout.preferredWidth: k.tight ? 40 : 80
                horizontalAlignment: Text.AlignRight
                text: line.e ? line.e.score : ""
                color: "white"
                font.pixelSize: 18
                font.weight: Font.Black
                font.features: {
                    "tnum": 1
                }
            }

            Text {
                Layout.preferredWidth: k.tight ? 62 : 90
                horizontalAlignment: Text.AlignRight
                text: line.e ? (line.e.ms / 1000).toFixed(2) + " s" : ""
                color: "#d8d8e0"
                font.pixelSize: 14
                font.features: {
                    "tnum": 1
                }
            }

            Text {
                visible: !k.tight
                Layout.preferredWidth: 70
                horizontalAlignment: Text.AlignRight
                text: line.e ? Qt.formatDate(new Date(line.e.when), "d MMM") : ""
                color: "#c2b2aa"
                font.pixelSize: 13
            }
        }
    }

    ColumnLayout {
        id: head
        x: (parent.width - width) / 2
        y: 20
        width: Math.min(720, parent.width - 28)
        spacing: 6

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            Text {
                Layout.fillWidth: true
                elide: Text.ElideRight
                text: "Leaderboard"
                color: "white"
                font.pixelSize: k.tight ? 26 : 34
                font.weight: Font.Black
                font.italic: true
            }

            LogosButton {
                text: "Back"
                onClicked: k.close()
            }
        }

        Text {
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            text: "Everybody's best ranked games. Most points first, then the shorter time."
            color: "#c2b2aa"
            font.pixelSize: 14
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Rectangle {
                Layout.alignment: Qt.AlignTop
                Layout.topMargin: 5
                implicitWidth: 8
                implicitHeight: 8
                radius: 4
                color: k.online ? "#5fd08a" : k.trouble ? "#ef6f6c" : "#e0a33a"
            }

            Text {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                textFormat: Text.PlainText
                text: k.online
                    ? "Online" + (k.is.count > 0 ? ", " + k.is.count + (k.is.count === 1 ? " score" : " scores") : "")
                    : k.missing
                    ? "The leaderboard needs Logos Delivery, and it isn't running. Install Delivery Module 0.4 or "
                        + "newer in the Package Manager, then restart Basecamp. All games work without it."
                    : k.net
                    ? k.g.sentence(k.net.text) + " " + k.net.fix
                    : "Connecting to Logos Delivery. This can take a minute."
                color: "#c2b2aa"
                font.pixelSize: 13
            }
        }
    }

    Flickable {
        x: head.x
        y: head.y + head.height + 14
        width: head.width
        height: parent.height - y - foot.height - 28
        contentHeight: rows.implicitHeight
        boundsBehavior: Flickable.StopAtBounds
        clip: true

        ColumnLayout {
            id: rows
            width: parent.width
            spacing: 6

            Repeater {
                model: k.list.length

                Line {
                    required property int index
                    Layout.fillWidth: true
                    e: k.list[index] || null
                }
            }

            Text {
                visible: k.mine !== null && k.mine.rank > k.list.length
                Layout.alignment: Qt.AlignHCenter
                text: "…"
                color: "#c2b2aa"
                font.pixelSize: 16
            }

            Line {
                visible: k.mine !== null && k.mine.rank > k.list.length
                Layout.fillWidth: true
                e: k.mine
            }

            Text {
                visible: k.list.length === 0
                Layout.fillWidth: true
                Layout.topMargin: 40
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
                text: k.online
                    ? "No scores have arrived yet. Play a ranked game and post one."
                    : "Scores show up here once it is connected."
                color: "white"
                font.pixelSize: 15
            }
        }
    }

    Text {
        id: foot
        x: head.x
        width: head.width
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 16
        wrapMode: Text.Wrap
        text: "Every score comes with a recording of its throws. This computer plays it again and only lists it if it "
            + "comes out the same."
        color: "#c2b2aa"
        font.pixelSize: 12
    }
}
