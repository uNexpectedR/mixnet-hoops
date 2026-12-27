import QtQuick
import QtQuick.Layouts
import Logos.Theme
import Logos.Controls

// The start page, over the shell's own: pick a game, pick a court, play. Everything else is under "More options", with
// what is set in a line. `g` is the shell with the game in it (Main.qml): what is chosen lives there, and so do the
// connection and the list.
Rectangle {
    id: m
    // fresh: the cards' pictures are being painted anew
    property var g: null
    property bool more: false

    // what has just been unfolded must be on the screen
    onMoreChanged: if (more)
        unfolded.restart()

    Timer {
        id: unfolded
        interval: 40
        onTriggered: {
            const end = extra.mapToItem(page, 0, extra.height).y + page.y + 26;
            slide.to = Math.max(flick.contentY, Math.min(flick.contentHeight, end) - flick.height);
            slide.restart();
        }
    }

    NumberAnimation {
        id: slide
        target: flick
        property: "contentY"
        duration: 180
        easing.type: Easing.OutCubic
    }
    property real time: 0
    readonly property int place: g && g.place !== undefined ? g.place : 4
    property real fresh: 0
    onPlaceChanged: again.restart()
    onVisibleChanged: if (visible)
        again.restart()

    NumberAnimation {
        id: again
        target: m
        property: "fresh"
        from: 0
        to: 1
        duration: 600
    }

    readonly property bool narrow: width < 940
    readonly property bool tight: width < 620
    readonly property bool can: g !== null && g.mode === "menu"
    readonly property var games: [
        {
            name: "Free Throw Challenge",
            line: "Five rounds, a racing heart",
            how: "Three free throws a round, and every round is worth more: first quiet, then wind, "
                + "darkness, a hidden bar and the last second. Your heart knocks your aim, so shoot between two "
                + "beats. Level at the end: a shootout."
        },
        {
            name: "Around the World",
            line: "15 shots, 5 spots, one clock",
            how: "Hold the mouse button or Space, let go in the green. Three balls from each of the five "
                + "spots, and the gold one counts double. Most points win."
        },
        {
            name: "Dunk Contest",
            line: "Hit the arrows in time",
            how: "Pick a dunk. Three, two, one, then press each arrow as it reaches the ring. Five judges "
                + "give up to ten points each."
        },
        {
            name: "Ranked",
            line: "Around the World alone, for the leaderboard",
            how: "Fifteen shots in 60 seconds, just you. Every spot has its own wind and distance: aim against "
                + "the wind, and look where the green is. Your throws are recorded, so anybody can check the score if "
                + "you post it."
        }
    ]
    readonly property bool alone: g !== null && g.kind === 3
    readonly property color line: "#3a2c28"
    readonly property color sub: "#c2b2aa"
    readonly property color fire: "#ff6a26"
    readonly property color mood: g ? g.mood : fire

    function go() {
        return page.y + parts.y + goes.y;
    }

    function details() {
        const k = g.kind;
        return (k === 2 ? g.dunks + " dunks each" : k === 0 ? g.round + " s a round" : g.seconds + " s")
            + (g.pairs ? "" : ", " + g.bots + (g.bots === 1 ? " bot" : " bots")) + ", "
            + ["easy", "normal", "hard"][g.level];
    }

    function start(open, priv) {
        if (m.can)
            g.want(function () {
                if (m.alone)
                    g.playRanked();
                else if (!open)
                    g.act(Object.assign({
                        do: "practice"
                    }, g.practiceWith));
                else {
                    g.priv = priv;
                    g.act(Object.assign({
                        do: "host",
                        "private": priv
                    }, g.hostWith));
                }
            });
    }

    function enter(code) {
        if (m.can && code !== "")
            g.want(function () {
                g.act({
                    do: "code",
                    code: code
                });
            });
    }

    color: "#0e0908"

    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
        onWheel: function (e) {
            e.accepted = true;
        }
    }

    // the court that is chosen, with people on it, behind it all
    // thirty a second are plenty here, and none while another program or another tab is in front
    FrameAnimation {
        property real due: 0
        running: m.visible && Qt.application.state === Qt.ApplicationActive && (m.g === null || m.g.front !== false)
        onTriggered: {
            due += Math.min(0.1, frameTime);
            if (due > 0.030) {
                m.time += due;
                due = 0;
                behind.stand();
            }
        }
    }

    Court {
        id: behind
        anchors.fill: parent
        court: m.place
        time: m.time
        festive: m.g !== null && m.g.festive
        racks: false
        still: false
        sharp: 0.5
        rage: 0.4
        fury: 0.6
        eye: Qt.vector3d(3.4 * Math.sin(m.time * 0.13), 2.2 + 0.3 * Math.sin(m.time * 0.21), 14.5)
        target: Qt.vector3d(0, 1.9, 5)
        Component.onCompleted: stand()

        function stand() {
            const P = [], Q = [], M = [], G = [];
            for (let i = 0; i < 4; i++) {
                const t = m.time;
                P.push((i - 1.5) * 2.5, 6.6 - (i % 3 ? 0.5 : 0), Math.PI, i);
                Q.push(0.09 + 0.03 * Math.sin(t * 1.7 + i), 0, 0, 0);
                M.push(0, -1, 0, i);
                G.push(0, Math.sin(t * 0.7 + i * 1.9), 0.4 * Math.sin(t * 0.31 + i * 2), 0);
            }
            people = P;
            poses = Q;
            moves = M;
            gaits = G;
        }
    }

    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop {
                position: 0
                color: "#800a0605"
            }

            GradientStop {
                position: 0.35
                color: "#c40a0605"
            }

            GradientStop {
                position: 1
                color: "#ec0a0605"
            }
        }
    }

    component Step: Row {
        property string no: ""
        property string text: ""
        spacing: 10

        Rectangle {
            width: 26
            height: 26
            radius: 13
            color: m.fire
            anchors.verticalCenter: parent.verticalCenter

            Text {
                anchors.centerIn: parent
                text: no
                color: "white"
                font.pixelSize: 15
                font.weight: Font.Black
            }
        }

        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: parent.text
            color: "white"
            font.pixelSize: 20
            font.bold: true
        }
    }

    property var waiting: null      // what was clicked last

    component Card: Box {
        tone: m.mood
        rim: 0.35
        radius: 14
    }

    component Choice: Row {
        property string name: ""
        property var words: []
        property int at: 0
        signal picked(int i)
        spacing: 6

        Text {
            anchors.verticalCenter: parent.verticalCenter
            width: 92
            text: parent.name
            color: "white"
            font.pixelSize: 14
        }

        Repeater {
            model: parent.words

            RtChip {
                required property int index
                required property string modelData
                text: modelData
                on: parent.at === index
                onClicked: parent.picked(index)
            }
        }
    }

    component Big: Box {      // something to do: what, and what happens then
        id: b
        property string text: ""
        property string says: ""
        property bool first: false
        signal clicked
        onClicked: m.waiting = b
        Layout.fillWidth: true
        implicitHeight: first ? 76 : 60
        radius: 10
        opacity: m.can ? 1 : 0.5
        fill: first ? (over.containsMouse ? "#ff7d3d" : m.fire) : over.containsMouse ? "#f0463a48" : "#e02c2430"
        border.color: activeFocus ? "white" : first ? "#ffc090" : Qt.rgba(m.mood.r, m.mood.g, m.mood.b, 0.45)
        border.width: activeFocus ? 2 : 1
        activeFocusOnTab: true
        Accessible.role: Accessible.Button
        Accessible.name: text
        Accessible.description: says
        Accessible.onPressAction: clicked()
        Keys.onSpacePressed: clicked()
        Keys.onReturnPressed: clicked()

        Column {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.leftMargin: 16
            anchors.rightMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            spacing: 2

            Text {
                text: b.text
                color: "white"
                font.pixelSize: b.first ? 24 : 16
                font.weight: b.first ? Font.Black : Font.Bold
            }

            Text {
                width: parent.width
                elide: Text.ElideRight
                text: m.waiting === b && m.g && m.g.wish !== null && !m.g.lobbyIn
                    ? "One moment, it's still getting ready."
                    : b.says
                color: b.first ? "#fff0e4" : m.sub
                font.pixelSize: 13
            }
        }

        MouseArea {
            id: over
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: b.clicked()
        }
    }

    Flickable {
        id: flick
        anchors.fill: parent
        contentWidth: width
        contentHeight: page.implicitHeight + 40
        boundsBehavior: Flickable.StopAtBounds
        clip: true
        visible: m.g !== null

        ColumnLayout {
            id: page
            x: Math.max(14, (flick.width - width) / 2)
            y: 20
            width: Math.min(1080, flick.width - 28)
            spacing: 16

            RowLayout {
                // the name of the game, and who's playing
                Layout.fillWidth: true
                spacing: 14

                Text {
                    Layout.fillWidth: true
                    elide: Text.ElideRight
                    text: m.g ? m.g.title : ""
                    color: "white"
                    font.pixelSize: m.tight ? 26 : 38
                    font.weight: Font.Black
                    font.italic: true
                    style: Text.Raised
                    styleColor: "#80ff4a10"
                }

                Box {
                    id: whoCard
                    implicitWidth: whoRow.width + 20
                    implicitHeight: 66
                    radius: 12
                    fill: overWho.containsMouse ? "#f03a3038" : dark
                    tone: m.mood
                    border.color: activeFocus ? "white" : Qt.rgba(tone.r, tone.g, tone.b, 0.45)
                    border.width: activeFocus ? 2 : 1
                    activeFocusOnTab: true
                    Accessible.role: Accessible.Button
                    Accessible.name: "Change name and player"
                    Keys.onSpacePressed: m.g.ask()
                    Keys.onReturnPressed: m.g.ask()

                    Row {
                        id: whoRow
                        x: 8
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: 12

                        Court {
                            id: face
                            width: 54
                            height: 54
                            sharp: 1
                            court: m.place
                            time: m.time
                            still: true
                            racks: false
                            eye: Qt.vector3d(0.25, 1.76, 8.35)
                            target: Qt.vector3d(0, 1.73, 7)
                            zoom: 0.42
                            people: [0, 7, Math.PI, 0]
                            poses: [0.1, 0, 0, 0]
                            moves: [0, -1, 0, m.g ? m.g.look : 0]
                            gaits: [0, 0, 0.18 * Math.sin(m.time * 0.5), 0]
                            clip: true

                            Rectangle {
                                anchors.fill: parent
                                color: "transparent"
                                border.color: m.fire
                                border.width: 2
                            }
                        }

                        Column {
                            anchors.verticalCenter: parent.verticalCenter
                            spacing: 1

                            Text {
                                width: Math.min(implicitWidth, m.tight ? 90 : 190)
                                elide: Text.ElideRight
                                textFormat: Text.PlainText
                                text: m.g && m.g.lobby.name ? m.g.lobby.name : "Peer 1"
                                color: "white"
                                font.pixelSize: 16
                                font.bold: true
                            }

                            Text {
                                text: m.g && m.g.lobby.name ? "Change name or player" : "Add a name or change player"
                                visible: !m.tight
                                color: "#ffb080"
                                font.pixelSize: 13
                            }

                            Text {
                                text: "Change"
                                visible: m.tight
                                color: "#ffb080"
                                font.pixelSize: 13
                            }
                        }
                    }

                    MouseArea {
                        id: overWho
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: m.g.ask()
                    }
                }
            }

            Box {
                // what went wrong, if anything
                Layout.fillWidth: true
                visible: m.g !== null && m.g.note !== ""
                implicitHeight: wrong.implicitHeight + 22
                radius: 8
                fill: "#e0401412"
                border.color: "#ef6f6c"

                Text {
                    id: wrong
                    x: 14
                    y: 11
                    width: parent.width - 60
                    text: m.g ? m.g.sentence(m.g.note) : ""
                    color: "white"
                    font.pixelSize: 14
                    wrapMode: Text.Wrap
                    textFormat: Text.PlainText
                }

                Text {
                    anchors.right: parent.right
                    anchors.rightMargin: 14
                    anchors.verticalCenter: parent.verticalCenter
                    text: "✕"
                    color: "white"
                    font.pixelSize: 15
                    Accessible.name: "Dismiss"

                    MouseArea {
                        anchors.fill: parent
                        anchors.margins: -12
                        cursorShape: Qt.PointingHandCursor
                        onClicked: m.g.note = ""
                    }
                }
            }

            GridLayout {
                id: parts
                Layout.fillWidth: true
                columns: m.narrow ? 1 : 2
                columnSpacing: 20
                rowSpacing: 16

                ColumnLayout {
                    // what, and where
                    Layout.fillWidth: true
                    Layout.preferredWidth: 640
                    Layout.alignment: Qt.AlignTop
                    spacing: 12

                    Step {
                        no: "1"
                        text: "Pick a game"
                    }

                    GridLayout {
                        columns: m.tight ? 1 : 2
                        columnSpacing: 10
                        rowSpacing: 10
                        Layout.fillWidth: true

                        Repeater {
                            model: 4

                            Box {
                                id: game
                                required property int index
                                readonly property int place: m.place
                                readonly property real fresh: m.fresh
                                readonly property var is: m.games[index]
                                readonly property bool on: m.g !== null && m.g.kind === index

                                function pick() {
                                    m.g.kind = index;
                                    m.g.choose({
                                        kind: index
                                    });
                                }
                                Layout.fillWidth: true
                                Layout.preferredWidth: 1
                                implicitHeight: m.tight ? 76 : 104
                                radius: 12
                                fill: on ? "#f0482010" : hovered.containsMouse ? "#f0342a30" : dark
                                tone: m.mood
                                border.color: activeFocus
                                    ? "white"
                                    : on
                                    ? m.fire
                                    : Qt.rgba(tone.r, tone.g, tone.b, 0.45)
                                border.width: on || activeFocus ? 3 : 1
                                activeFocusOnTab: true
                                Accessible.role: Accessible.RadioButton
                                Accessible.name: is.name + ". " + is.line
                                Accessible.checked: on
                                Accessible.onPressAction: pick()
                                Keys.onSpacePressed: pick()
                                Keys.onReturnPressed: pick()

                                // (kept as a picture: it only changes with the court)
                                Item {
                                    id: picture
                                    x: 4
                                    y: 4
                                    width: Math.round(height * 1.4)
                                    height: parent.height - 8
                                    layer.enabled: true

                                    Court {
                                        id: shot_
                                        anchors.fill: parent
                                        court: game.place
                                        time: 2.4 + 0.1 * game.fresh
                                        festive: false
                                        racks: game.index % 2 === 1
                                        zoom: 0.80
                                        fury: 0.35
                                        eye: [Qt.vector3d(1.15, 1.75, 8.1), Qt.vector3d(2.6, 2.5, 12.2),
                                            Qt.vector3d(-1.57, 1.45, 5.16), Qt.vector3d(-6.3, 2.2, 7.6)][game.index]
                                        target: [Qt.vector3d(-0.10, 2.35, 1.2), Qt.vector3d(0.1, 2.25, 3),
                                            Qt.vector3d(0.45, 2.35, 0.8), Qt.vector3d(-1.7, 2.3, 1.6)][game.index]
                                        people: [[0, 4.33, 0, 0], [0, 7.25, 0, 0], [0.624, 0.912, -0.6, 0],
                                            [-4.67, 5.54, 0.70, 0]][game.index]
                                        poses: [[0, 1, 0, 0.17], [0, 2, 0, 0.2], [0, 0, 0, 1.25],
                                            [0, 2, 0, 0.2]][game.index]
                                        moves: [[0, 0, 0, 0], [0, 0, 0, 2], [0, 0, 0, 1], [0, 0, 0, 3]][game.index]
                                        gaits: game.index === 1 ? [0, 0, 0, 0.4] : []
                                        heads: game.index === 2 ? [0.64, 3.39, 0.56, 0.9] : []
                                        tails: game.index === 2 ? [0.95, 3.0, 1.3, 0] : []
                                        balls: game.index === 0
                                            ? [0.02, 2.62, 3.95, 8]
                                            : game.index === 1
                                            ? [0.05, 4.0, 3.4, 8, 0.05, 3.75, 4.6, 0]
                                            : game.index === 2
                                            ? [0.639, 3.392, 0.56, 8]
                                            : [-2.4, 4.1, 2.85, 8]
                                        rolls: game.index === 1 ? [1, 1, 0, 1, 0, 1, 0, 0] : [0.5, 1, 0, 1]
                                        flier: game.index === 2
                                            ? [0.21, 3.232, 0.225, 1, -0.52, 2.8, 0.18, 1, 1, 0.625, 0.05, 0]
                                            : null
                                    }

                                    Mood {
                                        visible: game.index === 0
                                        anchors.fill: parent
                                        court: shot_
                                        colors: ["#ff9a4d"]
                                        people: [[0, 0, 4.33, 1]]
                                        dark: 0.86
                                        time: 3
                                    }
                                }

                                Column {
                                    id: words
                                    x: picture.width + 16
                                    anchors.verticalCenter: parent.verticalCenter
                                    width: parent.width - x - 10
                                    spacing: 3

                                    Text {
                                        width: parent.width
                                        elide: Text.ElideRight
                                        text: game.is.name
                                        fontSizeMode: Text.HorizontalFit
                                        minimumPixelSize: 9
                                        color: "white"
                                        font.pixelSize: 15
                                        font.weight: Font.Black
                                    }

                                    Text {
                                        width: parent.width
                                        wrapMode: Text.Wrap
                                        text: game.is.line
                                        color: game.on ? "#ffd8c0" : m.sub
                                        font.pixelSize: 13
                                    }
                                }

                                MouseArea {
                                    id: hovered
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: game.pick()
                                }
                            }
                        }
                    }

                    Text {
                        Layout.fillWidth: true
                        wrapMode: Text.Wrap
                        text: m.g ? m.games[m.g.kind].how : ""
                        color: "white"
                        font.pixelSize: 14
                        lineHeight: 1.15
                    }

                    Choice {
                        visible: !m.alone
                        name: "Teams"
                        words: m.tight ? ["None", "2 against 2"] : ["Everyone for themselves", "2 against 2"]
                        at: m.g && m.g.pairs ? 1 : 0
                        onPicked: function (i) {
                            m.g.pairs = i === 1;
                            m.g.choose({
                                pairs: i === 1
                            });
                        }
                    }

                    Step {
                        no: "2"
                        text: "Pick a court"
                        Layout.topMargin: 6
                    }

                    RowLayout {
                        spacing: 8
                        Layout.fillWidth: true

                        Repeater {
                            model: 5

                            Rectangle {
                                id: card
                                required property int index
                                readonly property bool on: m.g !== null && m.g.place === index

                                function pick() {
                                    m.g.place = index;
                                    m.g.choose({
                                        place: index
                                    });
                                }
                                Layout.fillWidth: true
                                Layout.preferredWidth: 1
                                implicitHeight: 82
                                radius: 8
                                color: on ? m.fire : "#2a1c18"
                                activeFocusOnTab: true
                                Accessible.role: Accessible.RadioButton
                                Accessible.name: m.g ? m.g.places[index] : ""
                                Accessible.checked: on
                                Accessible.onPressAction: pick()
                                Keys.onSpacePressed: pick()
                                Keys.onReturnPressed: pick()

                                Item {
                                    anchors.fill: parent
                                    anchors.margins: 3
                                    layer.enabled: true

                                    Court {
                                        anchors.fill: parent
                                        court: card.index
                                        time: 1
                                        eye: Qt.vector3d(5.6, 3.1, 9.4)
                                        target: Qt.vector3d(-0.3, 2.5, 0)
                                        zoom: 0.92
                                    }

                                    Rectangle {
                                        anchors.left: parent.left
                                        anchors.right: parent.right
                                        anchors.bottom: parent.bottom
                                        height: 22
                                        color: "#b0000000"

                                        Text {
                                            anchors.centerIn: parent
                                            text: m.g ? m.g.places[card.index] : ""
                                            color: "white"
                                            font.pixelSize: 13
                                            font.bold: card.on
                                        }
                                    }
                                }

                                Rectangle {
                                    anchors.fill: parent
                                    radius: 8
                                    color: "transparent"
                                    border.color: card.activeFocus ? "white" : card.on ? m.fire : "transparent"
                                    border.width: 3
                                }

                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: card.pick()
                                }
                            }
                        }
                    }

                    Card {
                        // the rest, with what is set in a line
                        visible: !m.alone
                        Layout.fillWidth: true
                        implicitHeight: extra.implicitHeight + 20

                        ColumnLayout {
                            id: extra
                            x: 14
                            y: 10
                            width: parent.width - 28
                            spacing: 10

                            Item {
                                Layout.fillWidth: true
                                implicitHeight: 24
                                activeFocusOnTab: true
                                Accessible.role: Accessible.Button
                                Accessible.name: "More options"
                                Keys.onSpacePressed: m.more = !m.more
                                Keys.onReturnPressed: m.more = !m.more

                                Text {
                                    anchors.verticalCenter: parent.verticalCenter
                                    text: "More options"
                                    color: parent.activeFocus ? "#ffb080" : "white"
                                    font.pixelSize: 14
                                    font.bold: true
                                }

                                Text {
                                    anchors.verticalCenter: parent.verticalCenter
                                    x: 112
                                    width: parent.width - 180
                                    elide: Text.ElideRight
                                    text: m.g ? m.details() : ""
                                    color: m.sub
                                    font.pixelSize: 13
                                }

                                Text {
                                    anchors.right: parent.right
                                    anchors.verticalCenter: parent.verticalCenter
                                    text: m.more ? "Close" : "Change"
                                    color: "#ffb080"
                                    font.pixelSize: 13
                                }

                                MouseArea {
                                    anchors.fill: parent
                                    anchors.margins: -8
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: m.more = !m.more
                                }
                            }

                            Choice {
                                visible: m.more && m.g.kind === 0
                                name: "Three balls in"
                                words: ["12 s", "15 s", "20 s"]
                                at: m.g ? [12, 15, 20].indexOf(m.g.round) : 0
                                onPicked: function (i) {
                                    m.g.round = [12, 15, 20][i];
                                    m.g.choose({
                                        round: m.g.round
                                    });
                                }
                            }

                            Choice {
                                visible: m.more && m.g.kind === 1
                                name: "Clock"
                                words: ["45 s", "60 s", "90 s"]
                                at: m.g ? [45, 60, 90].indexOf(m.g.seconds) : 0
                                onPicked: function (i) {
                                    m.g.seconds = [45, 60, 90][i];
                                    m.g.choose({
                                        seconds: m.g.seconds
                                    });
                                }
                            }

                            Choice {
                                visible: m.more && m.g.kind === 2
                                name: "Dunks each"
                                words: ["2", "3", "4"]
                                at: m.g && m.g.dunks ? m.g.dunks - 2 : 0
                                onPicked: function (i) {
                                    m.g.dunks = i + 2;
                                    m.g.choose({
                                        dunks: i + 2
                                    });
                                }
                            }

                            Choice {
                                visible: m.more && !m.g.pairs
                                name: "Bots"
                                words: ["1", "2", "3"]
                                at: m.g && m.g.bots ? m.g.bots - 1 : 0
                                onPicked: function (i) {
                                    m.g.bots = i + 1;
                                    m.g.choose({
                                        bots: i + 1
                                    });
                                }
                            }

                            Choice {
                                visible: m.more
                                name: "Bots play"
                                words: ["Easy", "Normal", "Hard"]
                                at: m.g && m.g.level ? m.g.level : 0
                                onPicked: function (i) {
                                    m.g.level = i;
                                    m.g.choose({
                                        level: i
                                    });
                                }
                            }

                            Text {
                                visible: m.more && m.g.pairs
                                Layout.fillWidth: true
                                wrapMode: Text.Wrap
                                text: "Team Fire against Team Storm. Bots take the empty places."
                                color: m.sub
                                font.pixelSize: 13
                            }

                            RowLayout {
                                id: relay
                                visible: m.more
                                Layout.fillWidth: true
                                spacing: 10
                                readonly property var r: m.g ? m.g.lobby.relay || ({}) : ({})

                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 1

                                    Text {
                                        text: "Help others connect"
                                        color: "white"
                                        font.pixelSize: 14
                                    }

                                    Text {
                                        Layout.fillWidth: true
                                        wrapMode: Text.Wrap
                                        text: "Passes on the games of players who can't reach each other. It "
                                            + "shows your internet address to others. You don't need it to play."
                                        color: m.sub
                                        font.pixelSize: 12
                                    }
                                }

                                RtChip {
                                    text: relay.r.on ? "On" : "Off"
                                    on: !!relay.r.on
                                    onClicked: m.g.command({
                                        do: "relay",
                                        on: !relay.r.on,
                                        port: relay.r.port || 47700
                                    }, function (x) {
                                        if (x && !x.ok)
                                            m.g.note = x.error;
                                    })
                                }

                                RtChip {
                                    text: "Settings"
                                    onClicked: if (m.g.lobbyIn)
                                        m.g.plain = true
                                }
                            }
                        }
                    }
                }

                ColumnLayout {      // go
                    id: goes
                    Layout.fillWidth: true
                    Layout.preferredWidth: 400
                    Layout.alignment: Qt.AlignTop
                    spacing: 12

                    Step {
                        no: "3"
                        text: "Play"
                    }

                    Big {
                        id: play
                        objectName: "play"
                        first: true
                        text: m.alone ? "Play ranked" : "Play now"
                        says: m.alone
                            ? "Alone. Starts right away."
                            : m.g
                            ? (m.g.pairs
                                ? "You and a bot against two bots"
                                : "Against " + (m.g.bots === 1 ? "a bot" : m.g.bots + " bots"))
                                + ". Starts right away."
                            : ""
                        onClicked: m.start(false, false)
                    }

                    Card {
                        visible: m.alone
                        Layout.fillWidth: true
                        implicitHeight: board.implicitHeight + 28

                        ColumnLayout {
                            id: board
                            x: 14
                            y: 14
                            width: parent.width - 28
                            spacing: 10

                            Text {
                                Layout.fillWidth: true
                                wrapMode: Text.Wrap
                                text: "Most points rank first, then the shorter time. After a game you can post your "
                                    + "score: nothing is sent before that."
                                color: "white"
                                font.pixelSize: 14
                                lineHeight: 1.15
                            }

                            Big {
                                text: "Leaderboard"
                                says: "Everybody's best games, over Logos Delivery."
                                onClicked: m.g.leaderboard.show()
                            }
                        }
                    }

                    Card {
                        visible: !m.alone
                        Layout.fillWidth: true
                        implicitHeight: others.implicitHeight + 28

                        ColumnLayout {
                            id: others
                            x: 14
                            y: 14
                            width: parent.width - 28
                            spacing: 10

                            RowLayout {
                                Layout.fillWidth: true

                                Text {
                                    Layout.fillWidth: true
                                    text: "Play with other people"
                                    color: "white"
                                    font.pixelSize: 16
                                    font.bold: true
                                }

                                Rectangle {
                                    width: 8
                                    height: 8
                                    radius: 4
                                    color: m.g && m.g.found ? "#5fd08a" : "#e0a33a"
                                }

                                Text {
                                    text: m.g && m.g.found ? "online" : "connecting"
                                    color: m.sub
                                    font.pixelSize: 12
                                }
                            }

                            Big {
                                text: "Start a game for everyone"
                                says: "It's in everybody's list. You warm up until somebody joins."
                                onClicked: m.start(true, false)
                            }

                            Big {
                                text: "Start a game for friends"
                                says: "Only they can join, with a code you send them."
                                onClicked: m.start(true, true)
                            }

                            Rectangle {
                                Layout.fillWidth: true
                                height: 1
                                color: m.line
                                Layout.topMargin: 4
                            }

                            Text {
                                text: "Join a game"
                                color: "white"
                                font.pixelSize: 15
                                font.bold: true
                            }

                            Repeater {
                                model: m.g ? m.g.sorted.length : 0

                                Rectangle {
                                    id: row
                                    required property int index
                                    readonly property var r: m.g.sorted[index] || ({
                                            name: "",
                                            info: "",
                                            players: 0,
                                            max: 4,
                                            ping: -1,
                                            id: ""
                                        })
                                    readonly property bool full: r.players >= r.max
                                    Layout.fillWidth: true
                                    implicitHeight: 54
                                    radius: 8
                                    color: "#33221d"
                                    border.color: r.id === m.g.best ? m.fire : "#6a4a3e"

                                    Column {
                                        x: 12
                                        anchors.verticalCenter: parent.verticalCenter
                                        width: parent.width - join.width - 34
                                        spacing: 2

                                        Text {
                                            width: parent.width
                                            elide: Text.ElideRight
                                            textFormat: Text.PlainText
                                            text: row.r.name
                                            color: "white"
                                            font.pixelSize: 14
                                            font.bold: true
                                        }

                                        Text {
                                            width: parent.width
                                            elide: Text.ElideRight
                                            textFormat: Text.PlainText
                                            text: row.r.players + " of " + row.r.max + " · " + row.r.info
                                                + (row.r.ping >= 0 ? " · " + row.r.ping + " ms" : "")
                                            color: m.sub
                                            font.pixelSize: 12
                                        }
                                    }

                                    LogosButton {
                                        id: join
                                        anchors.right: parent.right
                                        anchors.rightMargin: 10
                                        anchors.verticalCenter: parent.verticalCenter
                                        text: row.full ? "Full" : "Join"
                                        enabled: !row.full && m.can
                                        variant: enabled && row.r.id === m.g.best
                                            ? LogosButton.Variant.Primary
                                            : LogosButton.Variant.Secondary
                                        onClicked: m.g.act({
                                            do: "join",
                                            id: row.r.id
                                        })
                                    }
                                }
                            }

                            Text {
                                visible: m.g !== null && m.g.lobby.rooms.length === 0
                                Layout.fillWidth: true
                                wrapMode: Text.Wrap
                                text: !m.g
                                    ? ""
                                    : m.g.found
                                    ? "Nobody is playing right now. Start a game, and others will see it here."
                                    : m.g.longWait
                                    ? "Still no connection to other players. Check that you're online. It keeps trying."
                                    : "Looking for open games. The first time this takes a little while."
                                color: m.sub
                                font.pixelSize: 13
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 8

                                LogosTextField {
                                    id: code
                                    Layout.fillWidth: true
                                    placeholderText: "Code from a friend"
                                    textInput.onAccepted: m.enter(code.text.trim())
                                }

                                LogosButton {
                                    text: "Join"
                                    enabled: code.text.trim() !== "" && m.can
                                    onClicked: m.enter(code.text.trim())
                                }
                            }
                        }
                    }

                    Text {
                        visible: text !== ""
                        Layout.fillWidth: true
                        wrapMode: Text.Wrap
                        color: m.sub
                        font.pixelSize: 13
                        text: {
                            if (!m.g)
                                return "";
                            const k = m.g.kept;
                            if (m.alone)
                                return k.ranked
                                    ? "Your best: " + k.ranked.points + " points in " + (k.ranked.ms / 1000).toFixed(2)
                                        + " s."
                                    : "";
                            return m.g.kind === 0
                                ? (k.free && k.free.games > 0
                                    ? "Your best: " + k.free.best + " points. Won " + k.free.won + " of " + k.free.games
                                        + "."
                                    : "")
                                : m.g.kind === 1
                                ? (m.g.bestOf(m.g.seconds) > 0
                                    ? "Your best in " + m.g.seconds + " s: " + m.g.bestOf(m.g.seconds) + " points."
                                    : "")
                                : k.dunk > 0
                                ? "Your best dunk: " + k.dunk + " points."
                                : "";
                        }
                    }
                }
            }
        }
    }

    Rectangle {
        // one column only: Play is further down than the window goes, so it's here as well
        visible: m.narrow && flick.contentY + flick.height < go() + 150 && (!m.more || m.alone)
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: 84
        color: "#f20e0908"

        Rectangle {
            width: parent.width
            height: 1
            color: m.line
        }

        RowLayout {
            anchors.fill: parent
            anchors.margins: 12
            spacing: 10

            Big {
                Layout.preferredWidth: 1
                first: true
                implicitHeight: 60
                text: play.text
                says: play.says
                onClicked: m.start(false, false)
            }

            Big {
                Layout.preferredWidth: 1
                text: m.alone ? "Leaderboard" : "Play with other people"
                says: m.alone ? "Everybody's best games" : "Start or join a game"
                onClicked: {
                    if (m.alone)
                        m.g.leaderboard.show();
                    else
                        flick.contentY = Math.max(0, Math.min(flick.contentHeight - flick.height, go()));
                }
            }
        }
    }

    Rectangle {
        // on the way in
        anchors.fill: parent
        visible: m.g !== null && m.g.mode === "joining"
        color: "#d00a0605"

        MouseArea {
            anchors.fill: parent
        }

        ColumnLayout {
            anchors.centerIn: parent
            spacing: 14

            Text {
                Layout.alignment: Qt.AlignHCenter
                text: "Connecting…"
                color: "white"
                font.pixelSize: 22
                font.bold: true
            }

            Text {
                Layout.alignment: Qt.AlignHCenter
                Layout.maximumWidth: m.width - 40
                wrapMode: Text.Wrap
                horizontalAlignment: Text.AlignHCenter
                text: "Straight to the host if your networks allow it, through a relay if not."
                color: m.sub
                font.pixelSize: 13
            }

            LogosButton {
                Layout.alignment: Qt.AlignHCenter
                text: "Cancel"
                onClicked: m.g.command({
                    do: "leave"
                })
            }
        }
    }
}
