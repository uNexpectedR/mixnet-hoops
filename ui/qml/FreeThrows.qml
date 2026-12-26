import QtQuick

// The free throw challenge, over the court: the round and its clock, everybody's balls and hearts, our own pulse, the
// wind, what a round is about and how it went. `g` is "free" of the core's frame (play_free.cpp), `court` says where
// things are on the screen.
Item {
    id: h
    property var g: null
    property var roster: []
    property var court: null
    property var colors: []
    property int me: -1
    property bool playing: true
    property bool ready: false
    property bool quiet: false
    property real time: 0
    property int wind: 0
    property real blown: 0
    property bool resting: false
    property bool teams: false
    property var sides: [0, 1, 2, 3]
    signal shout
    property bool over: false       // the pointer is on the button for it

    // the view takes the clicks for the whole court: is this one for the button?
    function atCry(x, y) {
        return cry.visible && cry.contains(cry.mapFromItem(null, x, y));
    }

    readonly property bool on: g !== null && g.stage >= 0 && g.stage < 3 && !quiet
    readonly property bool tight: width < 900
    readonly property bool low: height < 560
    readonly property int twist: g ? g.twist : 0
    property color mood: "#ff9a52"
    property var totals: []
    readonly property color accent: ["#ff8a3c", "#46c8ff", "#a48bff", "#ff6fb0", "#ffcf4d", "#ff5038"][twist]
    readonly property var titles: ["WARM-UP", "WIND", "LIGHTS OUT", "BY FEEL", "THE LAST SECOND", "SHOOTOUT"]
    // which ball of the shootout
    readonly property var lines: ["Just you and the ring.", "It pushes the ball, harder every time. Aim against it.",
        "Only the ring is lit. Keep your nerve.", "Your bar is hidden. Let go when it feels right.",
        "Every heart races. Shoot between two beats.", "One ball each, until somebody is ahead."]
    readonly property int extra: g ? g.round - g.rounds : 0
    readonly property var row: g && g.rows[me] !== undefined ? g.rows[me] : null
    readonly property bool live: on && g.stage === 1 && playing && row !== null && !row.out
    // most points first, as the roster is
    readonly property var order: {
        const a = [];
        if (g)
            for (const p of roster)
                if (g.rows[p.id] !== undefined && (p.playing || ready))
                    a.push(p);
        return a;
    }

    readonly property var ours: order.filter(function (p) {
        return h.teams ? h.sides[p.id] === h.sides[h.me] : p.me;
    })
    readonly property var theirs: order.filter(function (p) {
        return h.ours.indexOf(p) < 0;
    })
    readonly property real side: table.visible ? table.x + table.width + 8 : 0
    readonly property int under: table.visible ? table.y + table.height : top.y + top.height

    function nameOf(id) {
        for (const p of roster)
            if (p.id === id)
                return p.name;
        return "";
    }

    function names(a) {
        return a.map(function (p) {
            return h.nameOf(p.id).toUpperCase();
        }).join(h.teams ? " & " : "  ");
    }

    function last(what) {
        if (g)
            for (let i = g.tells.length - 1; i >= 0; i--)
                if (g.tells[i][1] === what)
                    return g.tells[i];
        return null;
    }

    // big letters, slammed onto the screen
    component Blazon: Item {
        id: bz
        property string text: ""
        property real ms: 0
        property real len: 1000
        property real size: 90
        property color bright: "#fffaf0"
        property color low: h.accent
        property color edge: "#e0080608"
        width: face.implicitWidth
        height: face.implicitHeight
        visible: ms >= 0 && ms < len && text !== ""
        opacity: Math.max(0, Math.min(1, ms / 60, (len - ms) / 200))
        scale: 1 + 1.2 * Math.exp(-Math.max(0, ms) / 62) + ms * 0.00003

        Repeater {
            model: 12

            Text {
                required property int index
                text: bz.text
                color: bz.edge
                font: face.font
                x: Math.cos(index * Math.PI / 6) * bz.size * 0.045
                y: Math.sin(index * Math.PI / 6) * bz.size * 0.045 + bz.size * 0.02
            }
        }

        Text {
            id: face
            text: bz.text
            textFormat: Text.PlainText
            color: bz.bright
            font.pixelSize: Math.max(8, bz.size)
            font.weight: Font.Black
            font.italic: true
            font.letterSpacing: bz.size * 0.02
        }

        Item {
            y: parent.height * 0.54
            width: parent.width + bz.size * 0.2
            height: parent.height * 0.46
            clip: true

            Text {
                y: -parent.y
                text: bz.text
                textFormat: Text.PlainText
                color: bz.low
                font: face.font
            }
        }
    }

    component Lean: Matrix4x4 {
        property real by: 0
        matrix: Qt.matrix4x4(1, by, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1)
    }

    component Heart: Item {      // beats: beat 0-1, 1 just now
        id: ht
        property color color: "#ff4a4a"
        property real beat: 0
        property real size: 14
        width: size
        height: size
        scale: 1 + 0.28 * beat

        Rectangle {
            width: ht.size * 0.56
            height: width
            radius: width / 2
            color: ht.color
            x: 0
            y: ht.size * 0.06
            antialiasing: true
        }

        Rectangle {
            width: ht.size * 0.56
            height: width
            radius: width / 2
            color: ht.color
            x: ht.size * 0.44
            y: ht.size * 0.06
            antialiasing: true
        }

        Rectangle {
            width: ht.size * 0.545
            height: width
            color: ht.color
            rotation: 45
            x: (ht.size - width) / 2
            y: ht.size * 0.255
            antialiasing: true
        }
    }

    Wind {
        anchors.fill: parent
        wind: h.wind
        blown: h.blown
        time: h.time
        leaves: h.on && h.twist !== 0
        shown: h.live && !h.resting && h.court !== null && h.court.ring !== null
        tight: h.tight
        boxX: h.width / 2 - clock.width / 2 - 10 - boxWidth
        boxY: top.y
    }

    // above, in the middle: the clock and the rounds
    Column {
        id: top
        visible: h.on
        anchors.horizontalCenter: parent.horizontalCenter
        y: 12
        spacing: 6

        Box {
            id: clock
            visible: h.g !== null && h.g.stage !== 2
            readonly property real s: h.g ? h.g.stage === 1 ? h.g.left / 1000 : h.g.stage === 0 ? h.g.seconds : 0 : 0
            readonly property bool short_: h.g !== null && h.g.stage === 1 && s <= 5
            anchors.horizontalCenter: parent.horizontalCenter
            width: h.tight ? 92 : 118
            height: h.tight ? 46 : 58
            radius: 10
            fill: short_ ? "#f0a01818" : dark
            tone: h.accent
            border.color: short_ ? "#ffcf4d" : h.accent
            border.width: 2
            scale: short_ && s > 0
                ? 1 + 0.05 * Math.max(0, 1 - (s * 1000 % 1000 < 0 ? 0 : 1000 - s * 1000 % 1000) / 260)
                : 1

            Text {
                anchors.centerIn: parent
                text: h.g !== null && h.g.stage === 1 && h.g.late
                    ? "0"
                    : clock.short_
                    ? clock.s.toFixed(1)
                    : Math.ceil(clock.s)
                color: "white"
                font.pixelSize: h.tight ? 28 : 36
                font.weight: Font.Black
                font.features: {
                    "tnum": 1
                }
            }
        }

        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 4

            Repeater {
                model: h.g ? h.g.rounds : 5

                Box {
                    required property int index
                    readonly property bool now: h.g !== null && h.g.round === index + 1
                    readonly property bool gone: h.g !== null && h.g.round > index + 1
                    width: now ? (h.tight ? 58 : 74) : (h.tight ? 20 : 26)
                    height: h.tight ? 17 : 20
                    radius: 5
                    antialiasing: true
                    fill: now ? h.accent : gone ? "#b0606068" : dark
                    tone: h.mood
                    border.color: now ? "white" : "#50ffffff"

                    Behavior on width {
                        NumberAnimation {
                            duration: 260
                            easing.type: Easing.OutCubic
                        }
                    }

                    Text {
                        anchors.centerIn: parent
                        text: parent.now ? "Round " + (parent.index + 1) : parent.index + 1
                        color: parent.now ? "#15101a" : parent.gone ? "#ffffff" : "#a0ffffff"
                        font.pixelSize: h.tight ? 11 : 13
                        font.weight: Font.Black
                    }
                }
            }

            Box {
                visible: h.g !== null && h.g.round > h.g.rounds
                width: so.implicitWidth + 16
                height: h.tight ? 17 : 20
                radius: 5
                fill: h.accent
                border.color: "white"

                Text {
                    id: so
                    anchors.centerIn: parent
                    text: "Shootout" + (h.g && h.g.round > h.g.rounds + 1 ? ", ball " + (h.g.round - h.g.rounds) : "")
                    color: "white"
                    font.pixelSize: h.tight ? 11 : 13
                    font.weight: Font.Black
                }
            }
        }
    }

    // on the left: everybody, this round's balls, how fast their heart goes, their points
    ScoreBoard {
        id: table
        readonly property int most: {
            let n = 0;
            for (const p of h.order)
                n = Math.max(n, h.g.rows[p.id] ? h.g.rows[p.id].points : 0);
            return n;
        }

        visible: h.on && (h.g.stage === 1 || h.g.stage === 0 && !h.tight)
        x: 16
        y: h.tight ? 92 : 46
        low: h.low
        tone: h.mood
        teams: h.totals

        Repeater {
            model: h.order.length

            ScoreLine {
                id: ln
                required property int index
                readonly property var p: h.order[index] || ({
                        id: 0,
                        name: "",
                        me: false,
                        score: 0
                    })
                readonly property var r: h.g && h.g.rows[p.id] || ({
                        marks: "",
                        bpm: 72,
                        points: 0,
                        out: false
                    })
                name: p.name
                me: p.me === true
                tint: h.colors[p.id] || "white"
                points: r.points
                best: r.points > 0 && r.points === table.most
                tight: h.tight
                low: table.low
                opacity: r.out ? 0.45 : 1

                Rectangle {
                    width: marks_.width + 14
                    height: ln.height - 7
                    radius: 7
                    color: "#30000000"

                    Row {
                        id: marks_
                        anchors.centerIn: parent
                        spacing: h.tight ? 4 : 6

                        Repeater {
                            model: h.g ? h.g.balls : 3

                            Mark {
                                required property int index
                                size: h.tight ? 11 : 14
                                is: ln.r.marks.charAt(index) || "."
                                color: ln.tint
                                time: h.time
                            }
                        }
                    }
                }

                Row {
                    visible: !h.tight
                    anchors.verticalCenter: parent.verticalCenter
                    leftPadding: 6
                    spacing: 5
                    width: 56
                    readonly property real phase: h.time * ln.r.bpm / 60 + ln.p.id * 0.37

                    Heart {
                        anchors.verticalCenter: parent.verticalCenter
                        size: 13
                        color: ln.r.bpm > 125 ? "#ff3a3a" : ln.r.bpm > 100 ? "#ff7a5a" : "#c08088"
                        beat: ln.me && h.g
                            ? Math.exp(-h.g.beat / 120)
                            : Math.exp(-(parent.phase - Math.floor(parent.phase)) * 5)
                    }

                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: ln.r.bpm
                        color: ln.r.bpm > 125 ? "#ff8a80" : "#d8d8e0"
                        font.pixelSize: 13
                        font.bold: ln.r.bpm > 125
                        font.features: {
                            "tnum": 1
                        }
                    }
                }
            }
        }
    }

    // below: our heart, and what we have to shout with
    Row {
        id: below
        visible: h.live && !h.resting
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: h.low ? 10 : 18
        spacing: 12

        Box {
            id: strip
            readonly property int bpm: h.g ? h.g.bpm : 72
            readonly property real k: Math.max(0, Math.min(1, (bpm - 85) / 60))
            readonly property color c: Qt.rgba(1, 0.82 - 0.58 * k, 0.72 - 0.50 * k, 1)
            readonly property real just: h.g ? Math.exp(-h.g.beat / 130) : 0
            width: h.tight ? 178 : 268
            height: 52
            radius: 12
            fill: Qt.rgba(0.06 + 0.22 * k * just, 0.05, 0.07, 0.88)
            border.width: 2
            border.color: Qt.rgba(c.r, c.g, c.b, 0.35 + 0.65 * just)

            Heart {
                x: 13
                anchors.verticalCenter: parent.verticalCenter
                size: 24
                color: strip.c
                beat: strip.just
            }

            Text {
                id: rate
                x: 45
                anchors.verticalCenter: parent.verticalCenter
                text: strip.bpm
                color: "white"
                font.pixelSize: 25
                font.weight: Font.Black
                font.features: {
                    "tnum": 1
                }
            }

            ShaderEffect {
                x: 96
                y: 6
                width: parent.width - 106
                height: 40
                property real since: h.g ? h.g.beat : 0
                property real every: 60000 / Math.max(40, strip.bpm)
                property vector4d size: Qt.vector4d(width, height, 2000, 0)
                property vector4d color: Qt.vector4d(strip.c.r, strip.c.g, strip.c.b, 1)
                fragmentShader: "pulse.frag.qsb"
            }
        }

        Box {
            id: cry
            readonly property int n: h.g ? h.g.shouts : 0
            width: cryRow.width + 28
            height: 52
            radius: 12
            fill: n > 0 ? (h.over ? "#f0583418" : "#e83a2010") : dark
            border.width: 2
            border.color: n > 0 ? "#ffb14d" : "#40ffffff"
            opacity: n > 0 ? 1 : 0.6
            Accessible.role: Accessible.Button
            Accessible.name: "Shout"
            Accessible.onPressAction: h.shout()

            Row {
                id: cryRow
                anchors.centerIn: parent
                spacing: 10

                Rectangle {
                    width: 27
                    height: 27
                    radius: 6
                    color: cry.n > 0 ? "white" : "#80ffffff"
                    anchors.verticalCenter: parent.verticalCenter

                    Text {
                        anchors.centerIn: parent
                        text: "F"
                        color: "#15151b"
                        font.pixelSize: 16
                        font.weight: Font.Black
                    }
                }

                Column {
                    anchors.verticalCenter: parent.verticalCenter

                    Text {
                        text: "Shout at them"
                        color: "white"
                        font.pixelSize: 15
                        font.bold: true
                        visible: !h.tight
                    }

                    Text {
                        text: "Shout"
                        color: "white"
                        font.pixelSize: 15
                        font.bold: true
                        visible: h.tight
                    }

                    Text {
                        text: cry.n > 0 ? "Their hearts jump" : "3 of 3 earns one"
                        visible: !h.tight
                        color: "#d8c0a8"
                        font.pixelSize: 12
                    }
                }

                Row {
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 4

                    Repeater {
                        model: 3

                        Rectangle {
                            required property int index
                            width: 8
                            height: 20
                            radius: 4
                            color: index < cry.n ? "#ffb14d" : "#30ffffff"
                        }
                    }
                }
            }
        }
    }

    Box {
        visible: h.live && !h.resting && h.g.bpm >= 112 && h.g.round <= 3 && !h.low
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: below.top
        anchors.bottomMargin: 8
        width: nerve.implicitWidth + 24
        height: 26
        radius: 13
        tone: h.mood

        Text {
            id: nerve
            anchors.centerIn: parent
            text: "Every beat knocks your aim. Wait and it calms down."
            color: "#ffd8d0"
            font.pixelSize: 13
            font.bold: true
        }
    }

    // a round is announced
    Item {
        id: title
        readonly property var t: h.on && h.g.stage === 0 ? h.last(0) : null
        readonly property real span: h.g ? Math.max(1, h.g.span) : 1
        readonly property real ms: h.on && h.g.stage === 0 ? span - h.g.left : -1
        visible: ms >= 0 && ms < span
        anchors.fill: parent
        readonly property real come: Math.min(1, ms / 320)
        readonly property real k: 1 - Math.pow(1 - Math.max(0, come), 3)
        readonly property real away: Math.max(0, Math.min(1, (span - ms) / 260))
        readonly property real big: Math.min(112, h.width * 0.105, h.height * 0.17)
        readonly property real mid: h.height * 0.70

        Rectangle {
            antialiasing: true
            x: -80 - h.width * 1.2 * (1 - title.k)
            y: title.mid - title.big * 0.86
            width: h.width + 160
            height: title.big * 1.95
            color: "#d0080810"
            opacity: title.away
            transform: Lean {
                by: -0.20
            }

            Rectangle {
                width: parent.width
                height: 5
                color: h.accent
            }

            Rectangle {
                width: parent.width
                height: 5
                anchors.bottom: parent.bottom
                color: h.accent
            }
        }

        Box {
            anchors.horizontalCenter: parent.horizontalCenter
            y: title.mid - title.big * 0.86 - height / 2
            width: small.implicitWidth + 34
            height: 34
            radius: 8
            fill: h.accent
            opacity: title.k * title.away

            Text {
                id: small
                anchors.centerIn: parent
                text: (h.g && h.g.round > h.g.rounds
                    ? (h.extra > 1 ? "STILL LEVEL" : "LEVEL AT THE TOP")
                    : "ROUND " + (h.g ? h.g.round : 1) + (h.g && h.g.round === h.g.rounds ? ", THE LAST" : ""))
                color: h.twist === 5 ? "white" : "#15101a"
                font.pixelSize: 18
                font.weight: Font.Black
                font.letterSpacing: 1
            }
        }

        Blazon {
            text: h.extra > 1 ? "BALL " + h.extra : h.titles[h.twist]
            ms: title.ms - 160
            len: title.span - 200
            size: text.length > 11 ? title.big * 0.86 : title.big
            anchors.horizontalCenter: parent.horizontalCenter
            y: title.mid - title.big * 0.62
        }

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            y: title.mid + title.big * 0.66
            width: h.width - 40
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            maximumLineCount: 2
            fontSizeMode: Text.Fit
            minimumPixelSize: 12
            height: title.big * 0.36
            text: h.extra > 1 ? "The wind is back." : h.lines[h.twist]
            color: "white"
            font.pixelSize: Math.max(15, title.big * 0.21)
            font.bold: true
            opacity: Math.max(0, Math.min(1, (title.ms - 420) / 250)) * title.away
        }

        Box {
            anchors.horizontalCenter: parent.horizontalCenter
            y: title.mid + title.big * 1.09 + 12
            width: worth.implicitWidth + 30
            height: 32
            radius: 16
            tone: h.accent
            border.color: h.accent
            border.width: 2
            opacity: Math.max(0, Math.min(1, (title.ms - 700) / 250)) * title.away
            visible: h.g !== null && h.g.round <= h.g.rounds

            Text {
                id: worth
                anchors.centerIn: parent
                text: h.g
                    ? (h.g.worth === 1 ? "1 point a basket" : h.g.worth + " points a basket") + ", a clean one "
                        + (h.g.worth + 1)
                    : ""
                color: "white"
                font.pixelSize: 15
                font.bold: true
            }
        }
    }

    // … and looked back on
    Box {
        id: after
        readonly property real ms: h.on && h.g.stage === 2 ? Math.max(0, h.g.span - h.g.left) : -1
        readonly property var won: h.on && h.g.stage === 2 ? h.last(3) : null
        visible: ms >= 0 && h.g.stage === 2
        readonly property real k: 1 - Math.pow(1 - Math.min(1, Math.max(0, ms - 120) / 300), 3)
        anchors.horizontalCenter: parent.horizontalCenter
        y: h.height - (height + (h.low ? 12 : 34)) * k
        width: Math.min(h.width - 24, 520)
        height: sum.height + 30
        radius: 14
        tone: h.accent
        border.color: h.accent
        border.width: 2

        Column {
            id: sum
            x: 20
            y: 15
            width: parent.width - 40
            spacing: h.low ? 4 : 9

            Text {
                width: parent.width
                elide: Text.ElideRight
                textFormat: Text.PlainText
                text: !after.won
                    ? ""
                    : after.won[2] < 4
                    ? (after.won[2] === h.me ? "Your round" : h.nameOf(after.won[2]) + " takes the round")
                    : after.won[3] > 0
                    ? "Nobody ahead in this one"
                    : "Not one went in"
                color: h.accent
                font.pixelSize: 22
                font.weight: Font.Black
                font.italic: true
            }

            Repeater {
                model: after.visible ? h.order.length : 0

                Item {
                    id: one
                    required property int index
                    readonly property var p: h.order[index] || ({
                            id: 0,
                            name: ""
                        })
                    readonly property var r: h.g.rows[p.id] || ({
                            marks: "",
                            got: 0,
                            points: 0,
                            out: false
                        })
                    readonly property bool all: r.marks.length === 3 && r.marks.indexOf("0") < 0
                        && r.marks.indexOf(".") < 0 && r.marks.indexOf("o") < 0
                    width: sum.width
                    height: 28
                    visible: !r.out

                    Rectangle {
                        width: 5
                        height: 24
                        radius: 2.5
                        color: h.colors[one.p.id] || "white"
                        anchors.verticalCenter: parent.verticalCenter
                    }

                    Text {
                        x: 16
                        width: h.tight ? 76 : 128
                        anchors.verticalCenter: parent.verticalCenter
                        elide: Text.ElideRight
                        textFormat: Text.PlainText
                        text: one.p.name
                        color: "white"
                        font.pixelSize: 17
                        font.bold: true
                    }

                    Row {
                        x: h.tight ? 96 : 150
                        spacing: 7
                        anchors.verticalCenter: parent.verticalCenter

                        Repeater {
                            model: h.g.balls

                            Mark {
                                required property int index
                                size: 22
                                time: h.time
                                is: one.r.marks.charAt(index) || "."
                                color: h.colors[one.p.id] || "white"
                            }
                        }
                    }

                    Rectangle {
                        visible: one.all && !h.tight
                        x: 250
                        anchors.verticalCenter: parent.verticalCenter
                        width: full.implicitWidth + 18
                        height: 22
                        radius: 11
                        color: "#ffcf4d"

                        Text {
                            id: full
                            anchors.centerIn: parent
                            text: "3 of 3"
                            color: "#1a1408"
                            font.pixelSize: 13
                            font.weight: Font.Black
                        }
                    }

                    Text {
                        anchors.right: parent.right
                        anchors.rightMargin: 62
                        anchors.verticalCenter: parent.verticalCenter
                        text: "+" + one.r.got
                        color: one.r.got > 0 ? "#7dffb0" : "#80ffffff"
                        font.pixelSize: 19
                        font.bold: true
                    }

                    Text {
                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        text: one.r.points
                        color: "white"
                        font.pixelSize: 24
                        font.weight: Font.Black
                        font.features: {
                            "tnum": 1
                        }
                    }
                }
            }
        }
    }

    // the words
    readonly property var said: {
        if (!h.on)
            return ["", 0, 1];
        if (g.stage === 1) {
            const t = h.last(1);
            if (t && t[4] < 700)
                return ["SHOOT!", t[4], 700];
        }
        for (let i = g.tells.length - 1; i >= 0; i--) {
            const t = g.tells[i];
            if (t[1] === 2 && t[2] === h.me && t[4] < 1500)
                return ["PERFECT", t[4], 1500];
        }
        return ["", 0, 1];
    }

    Blazon {
        id: word
        text: h.said[0]
        ms: h.said[1]
        len: h.said[2]
        low: text === "PERFECT" ? "#ffcf4d" : h.accent
        size: Math.min(130, h.width * 0.125)
        anchors.horizontalCenter: parent.horizontalCenter
        y: h.height * 0.44 - height / 2
    }

    Box {
        visible: word.visible && word.text === "PERFECT"
        opacity: word.opacity
        anchors.horizontalCenter: parent.horizontalCenter
        y: word.y + word.height * 0.94
        width: gain.implicitWidth + 28
        height: 32
        radius: 16
        fill: "#e0301c10"
        border.color: "#ffb14d"
        border.width: 2

        Text {
            id: gain
            anchors.centerIn: parent
            text: "3 of 3. One more shout for you"
            color: "white"
            font.pixelSize: 15
            font.bold: true
        }
    }

    // before the first round: who against whom
    Item {
        id: vs
        visible: h.ready && !h.quiet && h.order.length > 1 && h.theirs.length > 0
        anchors.fill: parent
        property real k: 0
        onVisibleChanged: if (visible)
            enter.restart()

        NumberAnimation {
            id: enter
            target: vs
            property: "k"
            from: 0
            to: 1
            duration: 420
            easing.type: Easing.OutCubic
        }

        // under the faces: the camera goes round them meanwhile
        readonly property real tall: Math.min(130, h.height * 0.17)
        readonly property real mid: h.height * 0.64

        Rectangle {
            antialiasing: true
            width: parent.width * 0.62
            height: vs.tall
            x: -parent.width * 0.62 * (1 - vs.k) - 40
            y: vs.mid - height
            transform: Lean {
                by: -0.42
            }

            gradient: Gradient {
                orientation: Gradient.Horizontal

                GradientStop {
                    position: 0
                    color: Qt.darker(h.ours.length ? h.colors[h.ours[0].id] : "red", 2.6)
                }

                GradientStop {
                    position: 1
                    color: h.ours.length ? h.colors[h.ours[0].id] : "red"
                }
            }
        }

        Rectangle {
            antialiasing: true
            width: parent.width * 0.62
            height: vs.tall
            x: parent.width * (0.38 + 0.62 * (1 - vs.k)) + 40
            y: vs.mid + 10
            transform: Lean {
                by: -0.42
            }

            gradient: Gradient {
                orientation: Gradient.Horizontal

                GradientStop {
                    position: 0
                    color: h.theirs.length ? h.colors[h.theirs[0].id] : "blue"
                }

                GradientStop {
                    position: 1
                    color: Qt.darker(h.theirs.length ? h.colors[h.theirs[0].id] : "blue", 2.6)
                }
            }
        }

        Text {
            x: 34 - 300 * (1 - vs.k)
            y: vs.mid - vs.tall / 2 - height / 2
            width: parent.width * 0.44
            elide: Text.ElideRight
            textFormat: Text.PlainText
            text: h.names(h.ours)
            color: "white"
            font.pixelSize: vs.tall * 0.46
            fontSizeMode: Text.HorizontalFit
            minimumPixelSize: 12
            font.weight: Font.Black
            font.italic: true
            style: Text.Outline
            styleColor: "#80000000"
        }

        Text {
            horizontalAlignment: Text.AlignRight
            x: parent.width - width - 34 + 300 * (1 - vs.k)
            y: vs.mid + 10 + vs.tall / 2 - height / 2
            width: parent.width * 0.48
            elide: Text.ElideRight
            textFormat: Text.PlainText
            text: h.names(h.theirs)
            color: "white"
            font.pixelSize: vs.tall * (h.theirs.length > 1 ? 0.30 : 0.46)
            fontSizeMode: Text.HorizontalFit
            minimumPixelSize: 12
            font.weight: Font.Black
            font.italic: true
            style: Text.Outline
            styleColor: "#80000000"
        }

        Blazon {
            text: "VS"
            low: "#ff8a1f"
            ms: vs.k < 1 ? vs.k * 200 : 1000
            len: 1e9
            size: vs.tall * 0.95
            scale: 1 + 0.5 * (1 - vs.k)
            anchors.horizontalCenter: parent.horizontalCenter
            y: vs.mid + 5 - height / 2
        }
    }
}
