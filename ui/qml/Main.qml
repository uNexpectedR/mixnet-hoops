// MixNet Hoops: the view over around_the_world_core. RtShell (gamekit) has the menu, the connection, the standings and
// the frame loop; here is the court, a bar to let go of at the right moment, and what each of the four games needs.
import QtQuick
import QtQuick.Layouts

RtShell {
    id: root
    core: "around_the_world_core"
    title: "MixNet Hoops"
    tagline: "Keep your nerve at the line. Join a game, or start one."
    word: "game"
    words: "games"
    entering: root.kind === root.ranked ? "Drawing this game's winds…" : "Walking onto the court…"
    practice: "Practise against bots"
    meanwhile: "you can warm up"
    readonly property var hints: root.duel
        ? [["← ↑ ↓ →", "in time"], ["1–4", "call out"], ["T", "chat"], ["M", "sound"], ["Esc", "menu"]]
        : root.free
        ? [["Mouse", "aim"], ["Hold", "fill the bar"], ["Let go", "between two beats"], ["F", "shout"], ["T", "chat"],
            ["M", "sound"], ["Esc", "menu"]]
        : root.solo
        ? [["Mouse", "aim against the wind"], ["Hold", "fill the bar"], ["Let go", "shoot"], ["M", "sound"],
            ["Esc", "menu"]]
        : [["Mouse", "aim"], ["Hold", "fill the bar"], ["Let go", "shoot"], ["1–4", "call out"], ["T", "chat"],
            ["M", "sound"], ["Esc", "menu"]]
    help: root.duel
        ? "Your turn: pick a dunk with 1 to 4 or a click. Three, two, one, then press each arrow (or W A S "
            + "D) as it reaches the ring. The dunk comes by itself.\n"
            + "Hit the blue arrow, the jump, and at least half of the others, or it doesn't go in. Harder dunks "
            + "have more keys and can bring more points; the same dunk again brings five fewer. Five judges, ten "
            + "points each.\n" + "While you watch, 1 to 4 call something out. M turns the sound off and on."
        : root.free
        ? "Aim with the mouse or the arrow keys. Hold the mouse button or Space to fill the bar, let go in "
            + "the green.\n"
            + "Five rounds of three free throws. A basket is worth 1 point in the first round and 5 in the last, a "
            + "clean one 1 more. Wind, darkness and a hidden bar get in the way. Level at the top: a shootout.\n"
            + "Your heart beats faster with every throw and every round, and each beat knocks your aim. Shoot "
            + "between two beats, or wait until it calms down, but mind the clock.\n"
            + "Three of three earns you a shout. F or the right mouse button uses it: the others' hearts jump."
        : root.solo
        ? "Aim with the mouse or the arrow keys, against the wind. Hold the mouse button or Space to fill the bar, "
            + "let go in the green.\n"
            + "Three balls from each of the five spots: 3 points a basket, 6 for the gold ball. After three in a "
            + "row you're on fire: 1 more for every basket until you miss. Every spot has its own wind and distance. "
            + "With as many points, the shorter game ranks higher.\n"
            + "Your throws are recorded, but nothing is sent unless you post your score."
        : "Aim with the mouse or the arrow keys. Hold the mouse button or Space to fill the bar, let go in "
            + "the green.\n"
            + "Three balls from each of the five spots: 3 points a basket, 6 for the gold ball. After three in a "
            + "row you're on fire: 1 more for every basket until you miss. With as many points, whoever is through "
            + "sooner wins.\n" + "1 to 4 call something out, M turns the sound off and on."
    columns: ["Points", "Wins"]
    youWin: root.teams ? "Your team wins" : "You win"
    wins: root.teams && root.mate(0) !== "" ? "and " + root.mate(0) + " win" : "wins"
    dressesUp: true
    pictureChoice: true
    hostWith: ({
            title: root.lobby.name ? "" : "Peer 1's game",
            seconds: root.kind === 0 ? root.round : root.seconds,
            court: root.place,
            dunks: root.contest ? root.dunks : 0,
            free: root.kind === 0 ? 1 : 0,
            teams: root.pairs ? 1 : 0
        })
    practiceWith: ({
            seconds: root.kind === 0 ? root.round : root.seconds,
            court: root.place,
            dunks: root.contest ? root.dunks : 0,
            free: root.kind === 0 ? 1 : 0,
            teams: root.pairs ? 1 : 0,
            bots: root.bots,
            level: root.level
        })
    readonly property var places: ["Street", "Arena", "Beach", "Neon", "Inferno"]
    // the colour of the boxes' rims, one for each court
    readonly property color mood: ["#b79cff", "#6fb4ff", "#58dcc8", "#ff74d4",
        "#ff9a52"][root.f ? root.f.court : root.place]
    property bool plain: false      // the shell's own page, for what is set once: the relay's port and name
    settings: Component {
        ColumnLayout {
            spacing: 10

            RtSlide {
                name: "Sound"
                value: root.volume
                show: root.volume > 0 ? Math.round(root.volume * 100) + "%" : "off"
                onMoved: function (v) {
                    root.volume = Math.round(v * 20) / 20;
                }

                onDone: root.keep({
                    volume: root.volume
                })
            }

            Flow {
                Layout.fillWidth: true
                spacing: 6

                Text {
                    text: "Player"
                    color: root.cText
                    font.pixelSize: 14
                    width: 104
                    height: 30
                    verticalAlignment: Text.AlignVCenter
                }

                Repeater {
                    model: ["1", "2", "3", "4"]

                    RtChip {
                        required property int index
                        required property string modelData
                        text: modelData
                        on: root.look === index
                        onClicked: {
                            root.look = index;
                            root.keep({
                                look: index
                            });
                        }
                    }
                }
            }

            Row {
                visible: root.teams
                spacing: 6

                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: "Your team"
                    color: root.cText
                    font.pixelSize: 14
                    width: 104
                }

                Repeater {
                    model: root.teamNames

                    RtChip {
                        required property int index
                        required property string modelData
                        text: modelData
                        on: (root.side >= 0 ? root.side : root.me ? root.sides[root.me.id] : -1) === index
                        onClicked: root.side = index
                    }
                }

                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: "from the next game"
                    color: root.cSub
                    font.pixelSize: 12
                }
            }
        }
    }

    // The start page is up before the core has answered for the first time. What is chosen by then (`early`) is added
    // to what was saved, and what was asked for (`wish`) follows once the player has said who they are.
    property var early: ({})
    property var wish: null
    property bool askSoon: false

    function choose(v) {
        if (root.lobbyIn)
            root.keep(v);
        else
            root.early = Object.assign({}, root.early, v);
    }

    function want(go) {
        if (root.lobbyIn && root.kept.look !== undefined) {
            go();
            return;
        }
        root.wish = go;
        if (root.lobbyIn)
            root.ask();
    }

    function grant() {
        const go = root.wish;
        root.wish = null;
        if (go && root.mode === "menu")
            go();
    }

    // Opening the view leads to the start page. The core lives on when a view is closed, and would play on by itself.
    function leaveQuietly() {
        root.call("command", [JSON.stringify({
                do: "leave"
            })], null);
    }

    Component.onDestruction: root.leaveQuietly()

    onRestored: function (saved) {
        if (root.lobby.state !== "menu") {
            root.leaveQuietly();
            root.lobby.state = "menu";        // (the kit looks at it next)
        }
        const v = Object.assign({}, saved, root.early);
        if (Object.keys(root.early).length)
            root.keep(root.early);
        root.early = {};
        if (v.look >= 0 && v.look < 4) {
            root.look = v.look;
            if (root.askSoon)
                root.ask();
            else
                Qt.callLater(root.grant);
        } else
            root.ask();
        root.askSoon = false;
        if ([45, 60, 90].indexOf(v.seconds) >= 0)
            root.seconds = v.seconds;
        root.pairs = v.pairs === true;
        if (v.kind >= 0 && v.kind <= 3)
            root.kind = v.kind;
        if ([12, 15, 20].indexOf(v.round) >= 0)
            root.round = v.round;
        if ([2, 3, 4].indexOf(v.dunks) >= 0)
            root.dunks = v.dunks;
        if (v.place >= 0 && v.place < 5)
            root.place = v.place;
        if (v.bots >= 1 && v.bots <= 3)
            root.bots = v.bots;
        if (v.level >= 0 && v.level <= 2)
            root.level = v.level;
        if (v.volume >= 0 && v.volume <= 1)
            root.volume = v.volume;
    }

    // who you are: asked at the first start, and again from the menu
    property int look: 0
    property bool asking: false
    readonly property alias card: who

    // the shell's own boxes look like the others here: the standings, the Esc menu, the connection; Chat.qml has its
    // news
    Component {
        id: lining

        Box {
            z: -1
            anchors.fill: parent
            tone: root.mood
        }
    }

    function dressShell(i) {
        for (const c of i.children || []) {
            if (c === who || c instanceof Menu)
                continue;
            const big = c.radius === 12 && (c.color == "#ec141418" || c.color == root.cSurface && c.clip === true);
            if (big || c.radius === 5 && c.color == "#a0101014" && c.height === 24) {
                c.color = "transparent";
                if (big)
                    c.border.color = "transparent";
                lining.createObject(c, {
                    radius: big ? 16 : 12
                });
            } else if (c.spacing === 4 && c.anchors.rightMargin === 16)
                c.visible = false;
            else
                dressShell(c);
        }
    }

    // "somebody's game is open", while you practise: the shell puts it where the clock is
    function shellNote(i) {
        if (!i)
            return null;
        if (i.open !== undefined && i.radius === 6 && i.height === 28)
            return i;
        const c = i.children || [];
        for (let k = 0; k < c.length; k++) {
            const f = c[k] === who ? null : shellNote(c[k]);
            if (f)
                return f;
        }
        return null;
    }
    Component.onCompleted: {
        root.shellLoop = root.findLoop();
        root.dressShell(root);
        const n = shellNote(root);
        if (n) {
            n.anchors.horizontalCenter = undefined;
            n.x = 16;
            n.visible = Qt.binding(function () {
                return root.f !== null && !!root.f.net && root.f.net.path === "practice" && n.open !== null
                    && !root.menuOpen;
            });
            n.y = Qt.binding(function () {
                return n.parent.height - n.height - (root.width < 900 && root.free ? 84 : 16);
            });
        }
    }

    // the shell's own name field: the two say the same
    function shellName(i) {
        if (!i)
            return null;
        if (i.placeholderText === "Player")
            return i;
        const c = i.children || [];
        for (let k = 0; k < c.length; k++) {
            const f = c[k] === who ? null : shellName(c[k]);
            if (f)
                return f;
        }
        return null;
    }

    function ask() {
        if (!root.lobbyIn) {
            root.askSoon = true;
            return;
        }
        const f = shellName(root), n = f ? f.text : root.lobby.name || "";
        who.first = root.kept.look === undefined;
        who.look = root.look;
        root.asking = true;
        who.begin(n === "Player" ? "" : n);
    }

    function told() {
        root.look = who.look;
        root.keep({
            look: who.look
        });
        const n = who.name.trim(), f = shellName(root);
        if (f) {
            f.text = n;
            root.saveName();
        } else
            root.command({
                do: "name",
                name: n
            });
        root.asking = false;
        root.forceActiveFocus();
        Qt.callLater(root.grant);
    }

    Menu {
        parent: root
        anchors.fill: parent
        z: 40
        visible: !root.plain && !root.asking && (root.mode === "menu" || root.mode === "joining")
        g: root
    }

    Rectangle {
        parent: root
        z: 41
        visible: root.plain && root.mode === "menu"
        anchors.right: parent.right
        anchors.rightMargin: 24
        y: 24
        width: back.implicitWidth + 32
        height: 38
        radius: 19
        color: "#ff6a26"

        Text {
            id: back
            anchors.centerIn: parent
            text: "Back"
            color: "white"
            font.pixelSize: 15
            font.bold: true
        }

        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: root.plain = false
        }
    }

    Result {
        id: result
        parent: root
        anchors.centerIn: parent
        z: 42
        visible: root.finished && root.solo.state === "done" && !root.menuOpen && !ranks.open
        r: root.solo
        tally: root.solo ? root.f.tally[root.f.me.id] : [0, 0, 0, 0]
        name: root.lobby.name || "Peer"
        newBest: root.newBest
        tone: root.mood
        tight: root.tight
        onPost: {
            result.sending = true;
            result.trouble = "";
            root.command({
                do: "post"
            }, function (x) {
                result.sending = false;
                if (!x || !x.ok)
                    result.trouble = root.sentence(x && x.error || "It didn't work. Try again");
            });
        }

        onAgain: root.playRanked()
        onScores: ranks.show()
        onLeave: root.command({
            do: "leave"
        })
    }

    Ending {
        id: ending
        parent: root
        anchors.horizontalCenter: parent.horizontalCenter
        y: Math.max(final_.y + final_.height + 8, (parent.height - height) / 2)
        z: 42
        visible: root.ended && !root.menuOpen
        title: root.roster.length ? (root.roster[0].me ? root.youWin : root.roster[0].name + " " + root.wins) : ""
        roster: root.roster
        columns: root.columns
        tints: root.tints
        next: root.f && root.f.next ? root.f.next : null
        tone: root.mood
        tight: root.height < 600
        onAgain: {
            root.more = root.f.round;
            root.forceActiveFocus();
        }

        // with others in our game the kit's menu asks first: it would end for them, too
        onLeave: {
            if (root.lobby.match && root.humans > 0)
                root.menuOpen = true;
            else
                root.command({
                    do: "leave"
                });
        }
    }

    Ranks {
        id: ranks
        parent: root
        anchors.fill: parent
        z: 43
        g: root
    }

    readonly property alias leaderboard: ranks

    Who {
        id: who
        parent: root
        anchors.fill: parent
        z: 50
        visible: root.asking && root.mode === "menu"
        court: root.place
        festive: root.festive
        front: root.front
        goes: root.wish !== null
        onDone: root.told()
    }

    // two against two: a side has one colour
    property bool pairs: false
    property int side: -1
    readonly property bool teams: root.f !== null && root.f.teams === true
    readonly property var teamNames: ["Fire", "Storm"]
    readonly property var hues: [0, 1, 2, 3].map(function (i) {
        const p = root.roster.find(function (q) {
            return q.id === i;
        });
        return p ? p.color : i;
    })
    readonly property var tints: root.hues.map(function (c) {
        return root.players8[c];
    })
    readonly property var sides: root.teams ? root.hues : [0, 1, 2, 3]

    function mate(i) {
        const p = root.roster[i];
        if (!p)
            return "";
        for (const q of root.roster)
            if (q.id !== p.id && q.side === p.side)
                return q.me ? "you" : q.name;
        return "";
    }

    function total(k) {
        let n = 0;
        for (const p of root.roster)
            if (p.side === k)
                n += p.score;
        return n;
    }

    readonly property var totals: !root.teams ? [] : [0, 1].map(function (k) {
        return {
            name: root.teamNames[k],
            points: root.total(k),
            color: root.players8[k]
        };
    })

    function best(list) {
        let n = 0;
        for (const p of list)
            if (p.playing)
                n = Math.max(n, p.score);
        return n;
    }

    // the game to start: 0 free throws, 1 around the world, 2 dunk contest, 3 ranked. round: seconds for three balls
    property int kind: 0
    readonly property bool contest: kind === 2
    readonly property int ranked: 3
    property int round: 15
    // the free throws: the wind for the ball in our hand, how the light is, what a rival's shout does, who has the
    // round
    readonly property var free: root.f && root.f.free ? root.f.free : null
    property int shouted: 0
    property int seenTell: -1
    property int wonBy: -1
    property bool filming: false
    property real rattled: 0
    property int peak: 0
    property int wind: 0
    property real blow: 0
    property real blown: 0
    property real dark: 0
    property real hush: 0

    function heckle() {
        if (free && free.stage === 1 && free.shouts > 0)
            root.shouted = root.shouted % 1000000 + 1;
    }

    // all thrown, and the last has come down
    readonly property bool resting: free !== null && free.stage === 1 && me !== null && free.rows[me.id] !== undefined
        && (free.rows[me.id].out || free.cast >= free.balls && free.rows[me.id].marks.indexOf("o") < 0
            && f.who[0][5] > 2100)
    property int dunks: 3
    readonly property var duel: root.f && root.f.contest ? root.f.contest : null
    readonly property bool myDunk: root.duel !== null && root.me !== null && root.duel.id === root.me.id
        && root.f.phase !== root.over
    // the ranked game: alone, for the leaderboard (ranked_play.h)
    readonly property var solo: root.f && root.f.ranked ? root.f.ranked : null
    readonly property bool finished: root.solo !== null && root.f.phase === root.over
    // the other games: over, and the replay too
    readonly property bool ended: root.f !== null && root.f.ended === true
    onEndedChanged: if (!root.ended && root.mode === "playing" && !root.menuOpen && !root.chatting)
        root.forceActiveFocus()
    // the number of the game after which we want the next one, and of the one whose replay we have seen enough of
    property int more: -1
    property int skipped: -1

    function skip() {
        if (root.replay && root.replay.k > 0.1)
            root.skipped = root.f.round;
    }

    function playRanked() {
        const asked_ = root.mode === "playing";
        root.act({
            do: "ranked",
            court: root.place
        });
        if (asked_) {
            // from the last one's result: the picture starts anew, too
            root.got = root.asked + 1;
            root.f = null;
            root.rv = -1;
            root.roster = [];
            root.entered();
        }
    }

    property int place: 4
    property int bots: 1
    property int level: 1
    property real volume: 0.5

    function bestOf(sec) {
        return root.kept.best && root.kept.best[sec] > 0 ? root.kept.best[sec] : 0;
    }

    readonly property int warm: 0
    readonly property int ready: 1
    readonly property int going: 2
    readonly property int counting: 3
    readonly property int over: 4
    property int seconds: 60
    readonly property var me: root.f ? root.f.me : null
    readonly property color myColor: root.me ? root.tints[root.me.id] : "white"
    readonly property var replay: root.f && root.f.replay ? root.f.replay : null
    readonly property bool hot: root.me !== null && root.me.row >= 3
    readonly property var sayings: ["Nice shot!", "Wow!", "Too easy!", "Hurry up!"]
    property var say: null
    property bool newBest: false
    property bool ahead: false
    readonly property bool watching: root.f !== null && root.f.phase === root.going && !root.me.playing
    readonly property bool through: root.f !== null && (root.f.phase === root.going || root.f.phase === root.counting)
        && root.me.playing && !root.free && root.me.n >= 15
    // nobody to talk to there
    onChattingChanged: if (root.chatting && root.solo)
        Qt.callLater(function () {
            root.chatting = false;
            root.forceActiveFocus();
        })
    readonly property var spots: ["left corner", "left wing", "top", "right wing", "right corner"]

    // ==== the hands: hold to fill the bar, let go to shoot. All of it happens here, so what you see is what you throw.
    // the bar, 0 to 1000; -1: not on it
    property bool held: false
    property double heldAt: 0
    property real charge: -1
    // metres beside the ring
    property real pointer: 0
    property real nudge: 0
    property int turning: 0
    property bool byArrows: false
    property real aim: 0
    property var shot: null
    property double shotAt: 0
    property var last: null
    // ms from empty to full
    readonly property real fill: 1000

    // nobody's hands are still
    function sway(t, n) {
        return 0.14 * Math.sin(t * 1.7 + n * 2.4) + 0.05 * Math.sin(t * 4.1 + n);
    }

    function press() {
        if (!root.held) {
            root.held = true;
            root.heldAt = 0;
        }
    }

    function drop() {
        root.held = false;
        root.heldAt = 0;
        root.charge = -1;
    }

    function release() {
        if (root.charge >= 0 && root.me && !root.shot) {
            root.shot = {
                n: root.me.n,
                p: Math.round(root.charge),
                a: Math.round(root.aim * 1000)
            };
            root.shotAt = Date.now();
            root.last = {
                p: root.charge,
                lo: root.me.lo,
                hi: root.me.hi,
                cleanLo: root.me.cleanLo,
                cleanHi: root.me.cleanHi,
                n: root.me.n,
                at: Date.now(),
                why: ""
            };
        }
        root.drop();
    }

    hands: function (on) {
        return {
            volume: root.front ? Math.round(root.volume * 100) : 0,
            shout: root.shouted,
            look: root.look,
            side: root.side,
            say: root.say,
            pick: root.picked,
            keys: lane.sent,
            charge: on ? Math.round(root.charge) : -1,
            aim: Math.round(root.aim * 1000),
            shot: root.shot,
            again: root.more,
            skip: root.skipped
        };
    }

    property var picked: null

    function pickDunk(d) {
        if (root.myDunk && root.duel.stage === 0)
            root.picked = {
                turn: root.duel.turn,
                dunk: d
            };
    }

    onReleased: {
        root.drop();
        root.turning = 0;
    }

    onEntered: {
        root.plain = false;
        root.side = -1;
        root.shot = null;
        root.last = null;
        root.seenNews = -1;
        root.seenFeed = 0;
        root.talk = [];
        root.ahead = false;
        root.newBest = false;
        root.say = null;
        root.shouted = 0;
        root.seenTell = -1;
        root.wonBy = -1;
        root.more = root.skipped = -1;
        root.rattled = 0;
        root.wind = 0;
        root.peak = 0;
        result.sending = false;
        result.trouble = "";
        root.byArrows = false;
        root.nudge = 0;
        court.camera.reset();
        court.forget();
        root.touch();
        root.mouseAt = -1;
        root.drop();
    }

    onKeyDown: function (e) {
        root.touch();
        const arrow = e.key === Qt.Key_Left || e.key === Qt.Key_A
            ? 0
            : e.key === Qt.Key_Up || e.key === Qt.Key_W
            ? 1
            : e.key === Qt.Key_Right || e.key === Qt.Key_D
            ? 2
            : e.key === Qt.Key_Down || e.key === Qt.Key_S
            ? 3
            : -1;
        if (root.duel && arrow >= 0) {
            if (!e.isAutoRepeat)
                lane.hit(arrow);
        } else if (root.myDunk && root.duel.stage === 0 && e.key >= Qt.Key_1 && e.key <= Qt.Key_4)
            root.pickDunk(e.key - Qt.Key_1);
        else if (e.key === Qt.Key_Space) {
            if (!e.isAutoRepeat && root.replay)
                root.skip();
            else if (!e.isAutoRepeat && !root.duel)
                root.press();
        } else if (e.key >= Qt.Key_1 && e.key <= Qt.Key_4) {
            if (!e.isAutoRepeat && !root.solo)
                root.say = {
                    n: Date.now() % 1000000000,
                    what: e.key - Qt.Key_1
                };
        } else if (e.key === Qt.Key_F && root.free) {
            if (!e.isAutoRepeat)
                root.heckle();
        } else if (e.key === Qt.Key_M) {
            if (!e.isAutoRepeat) {
                root.volume = root.volume > 0 ? 0 : (root.kept.loud || 0.5);
                root.keep(root.volume > 0 ? {
                    volume: root.volume
                } : {
                    volume: 0,
                    loud: root.kept.volume || 0.5
                });
                root.cry(root.volume > 0 ? "Sound on" : "Sound off");
            }
        } else if (e.key === Qt.Key_Left || e.key === Qt.Key_A) {
            root.turning = -1;
            root.byArrows = true;
        } else if (e.key === Qt.Key_Right || e.key === Qt.Key_D) {
            root.turning = 1;
            root.byArrows = true;
        } else
            e.accepted = false;
    }

    onPressed: root.skip()

    onKeyUp: function (e) {
        if (e.key === Qt.Key_Space)
            root.release();
        else if ((e.key === Qt.Key_Left || e.key === Qt.Key_A) && root.turning < 0
            || (e.key === Qt.Key_Right || e.key === Qt.Key_D) && root.turning > 0)
            root.turning = 0;
    }

    // over the shell's own while the hands are on the game: it says where the pointer is, too
    MouseArea {
        parent: root
        anchors.fill: parent
        enabled: root.handsOn && root.f !== null && !root.f.ended && !root.replay && !root.duel && !root.finished
        visible: enabled
        hoverEnabled: true
        cursorShape: atLine.over ? Qt.PointingHandCursor : Qt.CrossCursor
        acceptedButtons: root.free ? Qt.LeftButton | Qt.RightButton : Qt.LeftButton
        onPositionChanged: function (e) {
            if (Math.abs(e.x - root.mouseAt) > 2)
                root.touch();
            root.point(e.x);
            atLine.over = root.free !== null && atLine.atCry(e.x, e.y);
        }

        onPressed: function (e) {
            root.touch();
            root.point(e.x);
            if (e.button === Qt.RightButton || root.free && atLine.atCry(e.x, e.y))
                root.heckle();
            else
                root.press();
        }

        onReleased: function (e) {
            if (e.button !== Qt.RightButton)
                root.release();
        }

        onCanceled: root.drop()
    }

    // the pointer on the screen; when there was last something to do for the camera behind the shooter
    property real mouseAt: -1
    property double touchedAt: 0

    function point(x) {
        root.byArrows = false;
        root.mouseAt = x;
        const h = court.ring;
        if (h)
            root.pointer = Math.max(-1.4, Math.min(1.4, (x - h[0]) / h[2]));
    }

    // ==== behind another tab: the shell's loop rests, and four answers a second keep the game, its best scores and its
    // news up to date, unheard. Basecamp says which tab is in front (isActiveTab); a view that is used is in front,
    // whatever it says.
    readonly property bool tabbed: typeof isActiveTab === "undefined" || isActiveTab === true
    property bool used: false
    readonly property bool front: root.tabbed || root.used
    onTabbedChanged: root.used = false

    function touch() {
        root.touchedAt = Date.now();
        if (!root.tabbed)
            root.used = true;
    }

    property var shellLoop: null

    function findLoop() {
        for (const o of root.resources)
            if (o !== frame && o.frameTime !== undefined && o.running !== undefined)
                return o;
        return null;
    }

    Binding {
        target: root.shellLoop
        property: "running"
        value: false
        when: !root.front && root.shellLoop !== null
    }

    Timer {
        interval: 250
        repeat: true
        running: !root.front && root.mode === "playing"
        onTriggered: {
            root.glance();
            root.step(0.05);
        }
    }

    // (counted from here, or the pause passes for a slow machine)
    onFrontChanged: {
        if (root.mode !== "playing")
            return;
        if (!root.front)
            root.letGo();
        else {
            root.fpsAt = Date.now();
            root.drawn = 0;
        }
        root.glance();
    }

    function glance() {
        const now = Date.now();
        root.flying = root.flying.filter(function (t) {
            return now - t < 1000;
        });
        if (root.flying.length >= 4)
            return;
        root.flying.push(now);
        const n = ++root.asked;
        root.call("frame", [JSON.stringify(Object.assign({
                rv: root.rv,
                grab: false,
                fps: root.fps,
                scale: Math.round(root.sharp * 100)
            }, root.hands(false)))], function (r) {
            root.flying.shift();
            if (n < root.got)
                return;
            root.got = n;
            root.take(r);
        });
    }

    // Basecamp may run a Shortcut several times for one press, all at once (Tab, for the standings): the first counts.
    property double boardAt: 0
    property bool boardTo: false
    onBoardChanged: {
        if (root.finished || root.ended) {
            // the points are there already: Tab goes to the buttons
            if (root.board) {
                root.board = false;
                (root.finished ? result : ending).begin();
            }
            return;
        }
        const now = Date.now(), again = now - root.boardAt < 25;
        root.boardAt = now;
        if (!again)
            root.boardTo = root.board;
        else if (root.board !== root.boardTo)
            root.board = root.boardTo;
    }

    FrameAnimation {
        id: frame
        running: root.mode === "playing" && root.f !== null && root.visible && root.front
        onTriggered: root.step(Math.min(0.05, frameTime))
    }

    function step(dt) {
        const f = root.f, me = root.me, now = Date.now();
        if (!f)
            return;
        if (root.duel) {
            lane.go();
            court.follow(dt);
            court.draw(f);
            return;
        }
        if (root.shot && (me.n !== root.shot.n || now - root.shotAt > 700))
            root.shot = null;
        // (the ring moves under it: the camera floats)
        court.follow(dt);
        if (!root.byArrows && root.mouseAt >= 0)
            root.point(root.mouseAt);
        if (root.turning)
            root.nudge = Math.max(-1.4, Math.min(1.4, root.nudge + root.turning * dt * 0.75));
        root.aim = (root.byArrows ? root.nudge : root.pointer) + root.sway(root.time, me.n)
            + (f.free ? f.free.knock / 1000 : 0);
        if (root.held && root.heldAt === 0 && me.can && !root.shot)
            root.heldAt = now;
        if (root.heldAt > 0) {
            if (!me.can) {
                root.heldAt = 0;
                root.charge = -1;
            } else {
                const t = (now - root.heldAt) / root.fill % 2;
                root.charge = 1000 * (t < 1 ? t : 2 - t);
            }
        }
        court.draw(f);
    }

    // ==== what came back
    // what to say at the ring: [{id, text, good, at, key}]
    property int seenNews: -1
    property var calls: []
    // what people wrote, and who came and went (Chat.qml)
    property int seenFeed: 0
    property var talk: []

    function hear(f) {
        const fresh = f.feed.filter(function (x) {
            return x.n > root.seenFeed;
        });
        if (!fresh.length)
            return;
        root.seenFeed = fresh[fresh.length - 1].n;
        root.talk = root.talk.concat(fresh.filter(function (x) {
            return !x.bot;
        }).map(function (x) {
            return {
                name: x.chat === undefined ? "" : x.by,
                color: root.players8[x.byC] || "white",
                text: x.chat !== undefined ? x.chat : x.join !== undefined ? x.join + " joined" : x.left + " left",
                at: root.time
            };
        })).slice(-40);
    }

    onTook: function (f, was) {
        root.hear(f);
        for (const n of f.news)
            if (n[0] > root.seenNews) {
                const first = root.seenNews < 0 && !was;
                root.seenNews = n[0];
                if (first)
                    continue;
                const mine = n[1] === f.me.id;
                if (f.free && f.phase !== root.warm && !mine && !n[3])
                    continue;
                if (mine && root.last && root.last.n === n[2]) {
                    const l = root.last;
                    root.last = Object.assign({}, l, {
                        why: n[3] ? (n[4] === "" ? "In" : n[4]) : n[4],
                        good: n[3]
                    });
                }
                root.calls = root.calls.filter(function (c) {
                    return Date.now() - c.at < 1700;
                }).concat([
                    {
                        key: n[0],
                        id: n[1],
                        mine: mine,
                        good: n[3],
                        gold: n[3] && n[6],
                        hot: n[3] && n[7] >= 3,
                        text: n[3]
                            ? (f.phase === root.warm
                                ? n[4] || "In"
                                : "+" + n[5] + (n[6] ? "  Gold!" : n[4] ? "  " + n[4] : ""))
                            : n[4],
                        at: Date.now()
                    }
                ]);
                if (n[3])
                    court.burst(n[6], n[7] >= 3, mine);
                if (mine && n[8] && !f.free)
                    root.cry("On fire!");
            }
        if (f.free) {
            root.freed(f, was);
            return;
        }
        if (was && f.phase === root.going && was.phase === root.ready) {
            root.cry("Go!");
            root.ahead = false;
            root.newBest = false;
        }
        if (was && f.phase === root.counting && was.phase === root.going)
            court.buzzed = Date.now();
        if (f.contest) {
            root.judged(f, was);
            return;
        }
        if (f.phase === root.going && f.me.playing && f.me.n > 2) {
            let other = 0, mine_ = 0;
            for (const p of root.roster)
                if (p.playing) {
                    if (p.me)
                        mine_ = p.score;
                    else
                        other = Math.max(other, p.score);
                }
            if (root.roster.length > 1) {
                if (mine_ > other && !root.ahead) {
                    root.ahead = true;
                    if (!shouting.running)
                        root.cry("You lead!");
                } else if (mine_ < other)
                    root.ahead = false;
            }
        }
        if (was && f.phase === root.over && was.phase !== root.over && f.me.playing && !f.contest) {
            if (f.ranked)
                root.recordRanked(f.ranked);
            else
                root.record(f);
        }
        if (was && f.phase === root.counting && was.phase === root.going)
            root.cry(root.me.playing && root.me.n < 15 ? "Time!" : "");
        if (was && f.phase === root.going && f.me.playing && f.me.n < 15 && f.me.spot > was.me.spot)
            root.cry(f.me.spot === 4 ? "Last spot" : "");
    }

    function freed(f, was) {      // what there is to feel at the line
        const g = f.free;
        if (g.stage === 1)
            root.peak = Math.max(root.peak, g.bpm);
        for (const t of g.tells)
            if (t[0] > root.seenTell) {
                const first = root.seenTell < 0 && !was;
                root.seenTell = t[0];
                if (first)
                    continue;
                const mine = t[2] === f.me.id;
                if (t[1] === 0) {
                    root.wonBy = -1;
                    root.wind = 0;
                } else if (t[1] === 2) {
                    court.burst(true, true, mine);
                    if (mine)
                        court.kick = Math.max(court.kick, 0.3);
                } else if (t[1] === 3) {
                    root.wonBy = t[2] < 4 ? t[2] : -1;
                    court.roar = Math.max(court.roar, 0.9);
                } else if (t[1] === 4 && !mine && f.me.playing && root.sides[t[2]] !== root.sides[f.me.id]) {
                    root.rattled = 1;
                    court.kick = Math.max(court.kick, 0.75);
                }
            }
        if (was && f.phase === root.going && was.phase === root.ready) {
            root.peak = 0;
            root.newBest = false;
        }
        if (was && f.phase === root.over && was.phase === root.going && f.me.playing) {
            const p = g.rows[f.me.id], k = root.kept.free || {}, n = p ? p.points : 0;
            root.newBest = n > (k.best || 0) && n > 0;
            root.keep({
                free: {
                    games: (k.games || 0) + 1,
                    won: (k.won || 0) + (root.roster.length && root.roster[0].me ? 1 : 0),
                    best: Math.max(k.best || 0, n)
                }
            });
        }
    }

    function cry(t) {
        if (t === "")
            return;
        shout.text = t;
        shouting.restart();
    }

    property int seenTurn: -1
    property int saidPoints: -1
    property bool slammed: false

    function judged(f, was) {      // what there is to say in a contest
        const c = f.contest;
        if (c.id === undefined) {
            return;
        }
        if (c.turn !== root.seenTurn) {
            root.seenTurn = c.turn;
            root.saidPoints = -1;
            root.slammed = false;
            if (c.id === f.me.id)
                root.cry("Your turn");
        }
        if (!root.slammed && c.stage > 0 && c.ms > c.slam + 10) {
            root.slammed = true;
            if (c.made) {
                court.burst(true, true, true);
                if (c.hits.length > 2 && c.hits.every(function (h) {
                    return Math.abs(h) <= 45;
                })) {
                    court.cracked = Date.now();
                    root.cry("Perfect!");
                } else if (c.id === f.me.id)
                    root.cry(c.names[c.dunk] + "!");
            } else if (c.id === f.me.id)
                root.cry("Off the ring");
        }
        if (c.points !== null && c.points !== undefined && root.saidPoints < 0) {
            root.saidPoints = c.points;
            if (c.points >= 45)
                court.roar = 1.4;
            if (c.id === f.me.id && f.phase === root.going && c.points > (root.kept.dunk || 0)) {
                root.newBest = true;
                root.keep({
                    dunk: c.points
                });
            }
        }
    }

    function record(f) {      // what's worth keeping of this game
        const p = root.mineOf(), t = f.tally[f.me.id], sec = String(f.seconds),
            best = Object.assign({}, root.kept.best || {}), v = {};
        if (!p || !t)
            return;
        root.newBest = p.score > (best[sec] || 0) && p.score > 0;
        if (root.newBest) {
            best[sec] = p.score;
            v.best = best;
        }
        if (t[2] > (root.kept.row || 0))
            v.row = t[2];
        if (v.best || v.row)
            root.keep(v);
    }

    function recordRanked(r) {
        const k = root.kept.ranked || {}, p = k.points || 0;
        root.newBest = r.points > p || r.points === p && p > 0 && r.ms < k.ms;
        if (root.newBest)
            root.keep({
                ranked: {
                    points: r.points,
                    ms: r.ms
                }
            });
    }

    readonly property var nobody: ({
            id: 0,
            name: "",
            me: false,
            playing: false,
            score: 0
        })

    function mineOf() {
        for (const p of root.roster)
            if (p.me)
                return p;
        return null;
    }

    function isPlaying(id) {
        for (const p of root.roster)
            if (p.id === id)
                return p.playing;
        return false;
    }

    function nameOf(id) {
        for (const p of root.roster)
            if (p.id === id)
                return p.name;
        return "";
    }

    // ==== the court
    Court {
        id: court
        anchors.fill: parent
        time: root.time
        festive: root.festive
        sharp: root.sharp
        detail: root.detail
        mine: root.myColor
        court: root.f ? root.f.court : root.place
        property var ring: null
        property var names: []
        property var dots: []
        property var says: []
        property real sinceNet: 99
        property var shake: [99, 0]
        property bool filmed: false
        readonly property Camera camera: Camera {
            game: root
            court: court
            onCut: cut.restart()
        }

        property double burstAt: 0
        property var burstOf: [0, 0]
        property double buzzed: 0
        property real punch: 0
        property real roar: 0
        property double cracked: 0
        property int crackTurn: -1
        onCrackedChanged: crackTurn = root.seenTurn
        // kick: the camera is shaken; hand: how much each is dribbling; loose: their arms hang
        property real kick: 0
        property var hand: [0, 0, 0, 0]
        property var loose: [0, 0, 0, 0]
        // a kick moves the picture, not the eye: the place needn't be painted again
        property real shakeX: 0
        property real shakeY: 0
        shirts: [0, 1, 2, 3].map(function (i) {
            const p = root.roster.find(function (q) {
                return q.id === i;
            });
            return p ? p.name : "";
        })
        readonly property var looks: [0, 1, 2, 3].map(function (i) {
            const p = root.roster.find(function (q) {
                return q.id === i;
            });
            return !p ? 0 : p.me ? root.look : p.look || 0;
        })
        transform: [
            Translate {
                x: court.shakeX
                y: court.shakeY
            },
            Scale {
                origin.x: court.width / 2
                origin.y: court.height * 0.42
                xScale: 1 + 0.014 * court.punch + 2.4 * court.kick * 0.012
                yScale: xScale
            }
        ]

        function burst(gold, hot, mine) {
            burstAt = Date.now();
            burstOf = [gold || hot ? 1 : mine ? 0.45 : 0.15, gold ? 1 : 0];
            if (mine)
                punch = gold || hot ? 1 : 0.45;
            roar = Math.max(roar, gold || hot ? 1 : 0.4);
        }

        net: Math.exp(-sinceNet * 3.2)
        bent: shake[0] < 1.2 ? 0.16 * shake[1] * Math.exp(-shake[0] * 5) * Math.sin(shake[0] * 46) : 0
        buzz: root.f && root.f.phase === root.counting ? 1 : 0
        glow: 0.12 + roar
        here: root.f && (root.f.phase === root.warm || root.f.phase === root.ready || root.f.phase === root.going)
            && !root.duel && !root.free && !root.watching && !root.through
            ? root.me.spot
            : -1

        function follow(dt) {      // which shot it is (Camera.qml), and what shakes and glows in it
            punch *= Math.exp(-dt * 7);
            roar *= Math.exp(-dt * 0.9);
            if (punch < 0.002)
                punch = 0;
            pop = Qt.vector4d((Date.now() - burstAt) / 1000, burstOf[0], burstOf[1], 0);
            kick *= Math.exp(-dt * 5.5);
            if (kick < 0.004)
                kick = 0;
            shakeX = kick * 0.011 * width * Math.sin(root.time * 71);
            shakeY = kick * 0.011 * height * Math.sin(root.time * 57 + 1);
            root.rattled *= Math.exp(-dt * 1.5);
            const g = root.free && root.f.phase === root.going && !root.replay ? root.free : null,
                hot = root.me && root.me.row >= 3;
            fury += (Math.min(1, (root.f.court === 4 ? 0.35 : 0) + (hot ? 0.25 + 0.75 * Math.min(1, roar) : 0)) - fury)
                * Math.min(1, dt * 6);
            if (g && (g.stage !== 1 || root.f.me.wait < 250))
                root.wind = g.stage === 1 ? g.puff : g.stage === 0 && g.twist === 1 ? 2 : 0;
            else if (root.solo) {
                if (root.f.phase === root.ready || root.f.me.wait < 1000)
                    root.wind = root.f.phase <= root.going ? root.solo.wind : 0;
            } else if (!g)
                root.wind = 0;
            root.blow += (root.wind - root.blow) * Math.min(1, dt * 3.5);
            if (Math.abs(root.blow) < 0.03)
                root.blow = 0;
            root.blown = (root.blown + root.blow * dt) % 10000;
            const late_ = g !== null && g.twist >= 4 && g.stage < 2;
            root.dark += ((g && g.twist === 2 && g.stage < 2 ? 1 : late_ ? 0.42 : 0) - root.dark)
                * Math.min(1, dt * (g && g.stage === 2 ? 5 : 9));
            if (root.dark < 0.004)
                root.dark = 0;
            root.hush += ((late_ ? 1 : g && g.stage === 1 ? 0.30 : 0) - root.hush) * Math.min(1, dt * 2.5);
            if (root.hush < 0.004)
                root.hush = 0;
            if (late_)
                roar = Math.max(roar, 0.35);
            racks = !root.duel && !root.free;
            crack = root.f.contest && Date.now() - cracked < 12000
                && (root.f.phase === root.going || root.f.phase === root.warm) && root.seenTurn === crackTurn
                ? (Date.now() - cracked) / 1000
                : -1;
            const f = root.f, now = Date.now();
            root.filming = false;
            if (root.replay) {
                const r = root.replay;
                if (!filmed) {
                    filmed = true;
                    burstAt = 0;
                }
                if (!root.duel)
                    camera.best(r, f.who[0], f.balls.length ? f.balls[0] : null, dt);
                else if (f.poses.length) {
                    camera.bestDunk(r, f.poses[0], dt);
                    if (r.fly > 1 && r.fly < 1.1 && now - burstAt > 1500)
                        burst(true, true, true);
                }
            } else {
                filmed = false;
                const w = f.who[0],
                    who_ = g !== null && g.stage === 2 && root.wonBy >= 0 && g.left < g.span - 350
                        ? f.who.find(function (q) {
                    return q[0] === root.wonBy;
                }) : undefined,
                    last_ = g !== null && g.stage === 1 && g.twist >= 4 && g.cast >= g.balls
                        ? f.balls.find(function (b) {
                    return b[0] === root.me.id && !b[9];
                }) : undefined;
                if (f.phase === root.over && !root.solo)
                    camera.standings(dt);
                else if (root.duel)
                    camera.ringside(root.duel, f.poses.find(function (q) {
                        return q[0] === root.duel.id;
                    }), dt);
                else if (who_) {
                    root.filming = true;
                    camera.won(who_, (g.span - 350 - g.left) / 1000, dt);
                } else if (g !== null && g.stage === 0 && w && !root.watching)
                    camera.title(g.round - 1, f, 1 - g.left / Math.max(1, g.span), dt);
                else if (last_)
                    camera.chase(last_, dt);
                else if (f.phase === root.ready && w)
                    camera.ready(f, dt);
                else if (!w || root.watching || root.through || root.resting || root.finished) {
                    const some = f.who.filter(function (q) {
                        return g
                            ? !g.rows[q[0]].out && /[.o]/.test(g.rows[q[0]].marks)
                            : q[8] < 15 && root.isPlaying(q[0]);
                    }).map(function (q) {
                        return q[0];
                    });
                    camera.roam(f, some.length ? some : f.who.map(function (q) {
                        return q[0];
                    }), dt);
                } else if (f.phase === root.warm && now - root.touchedAt > 7000)
                    camera.roam(f, f.who.map(function (q) {
                        return q[0];
                    }), dt);
                else if (root.free)
                    camera.free(w, dt, root.held);
                else
                    camera.play(w, dt, root.held);
            }
            ring = at(0, 3.05, 0);
        }

        function ease(a, b, x) {
            const t = Math.max(0, Math.min(1, (x - a) / (b - a)));
            return t * t * (3 - 2 * t);
        }

        // how somebody stands: [knees, arms (1 over the head, 2 after the ball, below 0: up in joy), -, off the ground]
        function pose(charge, since, has, k, joy) {
            if (charge >= 0) {
                const c = charge / 1000;
                return [0.08 * (1 - c) + ease(0, 0.3, c) * (1 - ease(0.42, 0.72, c)), ease(0.25, 0.68, c), 0,
                    0.17 * ease(0.5, 0.75, c)];
            }

            // after the ball, and down onto soft knees
            if (since < 850) {
                const t = since / 1000;
                return [0.44 * ease(150, 290, since) * (1 - ease(330, 780, since)),
                    1 - ease(440, 820, since) + ease(0, 110, since) * (1 - ease(340, 620, since)), 0,
                    Math.max(0, 0.17 + 0.85 * t - 4.9 * t * t)];
            }
            if (joy > 0 && !has) {
                const h = Math.abs(Math.sin(root.time * 6.5 + k));
                return [0.35 * joy * (1 - h), -joy, 0, 0.22 * joy * h];
            }
            return [0.09 + 0.03 * Math.sin(root.time * 1.7 + k), has ? 0.04 + 0.03 * Math.sin(root.time * 2.1 + k) : 0,
                0, 0];
        }

        // how they get about: the legs go by the way that is covered, they turn to where they run, and look at what
        // matters
        property var gait: [0, 1, 2, 3].map(function () {
            return {
                on: false,
                x: 0,
                z: 0,
                vx: 0,
                vz: 0,
                v: 0,
                at: 0,
                big: 0,
                face: 0,
                yaw: 0,
                up: 0,
                knees: 0.1,
                arms: 0,
                jump: 0,
                way: 0
            };
        })

        function forget() {
            for (const g of gait)
                g.on = false;
        }

        function turned(a) {
            while (a > Math.PI)
                a -= 2 * Math.PI;
            while (a < -Math.PI)
                a += 2 * Math.PI;
            return a;
        }

        function walk(id, x, z, face, dt) {
            const g = gait[id], dx = x - g.x, dz = z - g.z, d = Math.hypot(dx, dz), e = Math.min(1, dt * 13);
            if (!g.on || d > 1.6) {
                g.on = true;
                g.vx = g.vz = g.v = g.big = 0;
                g.face = face;
                g.fresh = true;
            } else {
                g.fresh = false;
                g.vx += (dx / dt - g.vx) * e;
                g.vz += (dz / dt - g.vz) * e;
                g.v = Math.hypot(g.vx, g.vz);
                g.at += 2 * Math.PI * d / (1.10 + 0.20 * g.v);
                g.big += (Math.min(1.02, g.v / 3.4) - g.big) * Math.min(1, dt * 11);
                if (g.big < 0.015)
                    g.big = 0;
                const go = ease(0.5, 1.6, g.v), want = face + go * turned(Math.atan2(g.vx, -g.vz) - face);
                g.face = turned(g.face + turned(want - g.face) * Math.min(1, dt * 10));
            }
            g.x = x;
            g.z = z;
            return g;
        }

        function look(g, y, tx, ty, tz, dt) {      // turns the head there, as far as it goes
            const s = Math.sin(g.face), c = Math.cos(g.face), dx = tx - g.x, dz = tz - g.z,
                a = Math.atan2(dx * c + dz * s, dx * s - dz * c), e = g.fresh ? 1 : Math.min(1, dt * 7),
                yaw = Math.abs(a) > 2.5 ? 0 : Math.max(-1.1, Math.min(1.1, a)),
                up = Math.max(-0.4, Math.min(0.62, Math.atan2(ty - y, Math.max(0.6, Math.hypot(dx, dz)))));
            g.yaw += (yaw - g.yaw) * e;
            g.up += (up - g.up) * e;
        }

        function spotOf(n) {
            return Math.floor(n / 3);
        }

        function rack(spot, left, B, R) {      // the balls still on it, the gold one last
            const s = [[-6.75, 0.2], [-5.5538, 4.6602], [0, 7.25], [5.5538, 4.6602], [6.75, 0.2]][spot],
                d = Math.hypot(s[0], s[1]), ox = s[0] / d, oz = s[1] / d;
            for (let j = 3 - left; j < 3; j++) {
                if (B.length >= 48)
                    return;
                const x = -1.22 - (j - 1) * 0.39;
                B.push(s[0] + oz * x - ox * 0.5, 0.848, s[1] - ox * x - oz * 0.5, j === 2 ? 9 : 8);
                R.push(j * 2.1 + spot, oz, -ox, 1);
            }
        }

        function draw(f) {
            const P = [-1, -1, -1, -1].reduce(function (a) {
                return a.concat([0, 0, 0, -1]);
            }, []), Q = new Array(16).fill(0), B = [], R = [], H = [], A = [], T = [], S = [],
                U = new Array(16).fill(0), M = new Array(16).fill(0), G = new Array(16).fill(0),
                dt = Math.max(0.004, Math.min(0.05, frame.frameTime)), heads_ = {}, g = f.free || null,
                flying = f.balls.filter(function (b) {
                return !b[8] && !b[9];
            });
            for (let j = 0; j < 4; j++)
                M[j * 4 + 3] = looks[j];
            const over_ = f.phase === root.over && !root.replay;
            sinceNet = f.swing;
            shake = f.shake;
            const fire = function (x, y, z, tx, ty, tz, k, gold) {
                if (A.length < 32) {
                    A.push(x, y, z, k);
                    T.push(tx, ty, tz, gold);
                }
            };
            const hue = root.hues;
            flier = f.flier && !over_ ? f.flier : null;
            if (f.contest && !over_)
                for (const p of f.poses) {
                    const id = p[0];
                    P[id * 4] = p[1];
                    P[id * 4 + 1] = p[2];
                    P[id * 4 + 2] = p[3];
                    P[id * 4 + 3] = hue[id];
                    for (let j = 0; j < 4; j++)
                        Q[id * 4 + j] = p[4 + j];
                    const n_ = walk(id, p[1], p[2], p[3], dt), up_ = id === f.contest.id,
                        star = up_ ? null : f.poses.find(function (q) {
                        return q[0] === f.contest.id;
                    });
                    if (star)
                        look(n_, 1.72, star[1], 1.6 + star[7], star[2], dt);
                    else
                        look(n_, 1.72 + p[7], 0, 2.9, 0, dt);
                    G[id * 4] = p[8];
                    G[id * 4 + 1] = up_ ? 0 : Math.sin(root.time * 0.7 + id * 1.9);
                    G[id * 4 + 2] = n_.yaw;
                    G[id * 4 + 3] = n_.up;
                    M[id * 4 + 1] = up_
                        ? (f.contest.stage === 2 ? -ease(f.contest.slam + 700, f.contest.slam + 1300, f.contest.ms) : 0)
                        : -1;
                    const h = at(p[1], 2.12 + p[7] + 0.45 * Math.abs(Math.min(0, p[5])), p[2]);
                    if (h) {
                        heads_[id] = h;
                        if (!root.replay && (id !== f.contest.id || f.contest.stage !== 1))
                            H.push([id, h[0], h[1], h[2]]);
                    }
                }
            else
                for (let i = 0; i < f.who.length && i < 4; i++) {
                    // beside the standings, the winner first
                    const w = f.who[i], mine = i === 0 && !root.watching && !root.replay, id = w[0],
                        c = mine && root.charge >= 0 ? root.charge : mine && root.shot ? root.shot.p : w[3], on = w[6];
                    if (over_) {
                        let k = root.roster.findIndex(function (p) {
                            return p.id === id;
                        });
                        k = Math.max(0, k);
                        w[1] = (k % 2 ? 1 : -1) * (k < 2 ? 3.5 : 4.75);
                        w[2] = k < 2 ? 7 : 6.1;
                    }
                    const win = over_ && root.roster.length > 0
                        && (root.teams ? root.roster[0].side === hue[id] : root.roster[0].id === id),
                        decided = g !== null && g.stage === 2 && !over_ && !root.replay && root.wonBy === id
                            && g.left < g.span - 200,
                        glad = decided
                            ? 1
                            : win
                            ? 1
                            : root.replay
                            ? (r_in(f) ? 1 : 0)
                            : f.me && !over_ && w[9] > 0 && (w[9] >= 3 || !g && w[8] % 3 === 0)
                            ? ease(1500, 1100, w[10]) * ease(0, 160, w[10])
                            : 0;
                    // facing: turned about y so that z' looks at the ring
                    const p = pose(c, w[5], w[7], id * 2, glad), toRing = Math.atan2(-w[1], w[2]),
                        m_ = walk(id, w[1], w[2], over_ ? Math.PI : toRing, dt), face = m_.face;
                    // from one to the next without a jerk
                    {
                        const e = m_.fresh ? 1 : Math.min(1, dt * 24);
                        m_.knees += (p[0] - m_.knees) * e;
                        m_.arms += (p[1] - m_.arms) * e;
                        m_.jump += (p[3] - m_.jump) * Math.min(1, e * 1.6);
                        p[0] = m_.knees;
                        p[1] = m_.arms;
                        p[2] = Math.sin(m_.at) * m_.big;
                        p[3] = m_.jump;
                    }

                    // what they look at: fire on its way to them, a ball in the air, now and then each other, the ring
                    {
                        let to = [0, 2.95, 0];
                        const own_ = flying.find(function (b) {
                            return b[0] === id;
                        }), any = own_ || (w[7] ? undefined : flying[0]),
                            other = f.who.length > 1 && Math.sin(root.time * 0.61 + id * 2.3) > 0.86 && c < 0
                                && w[5] > 1500
                                ? f.who[(i + 1) % f.who.length]
                                : null;
                        if (over_)
                            to = [eye.x, eye.y, eye.z];
                        else if (any)
                            to = [any[1], any[2], any[3]];
                        else if (other)
                            to = [other[1], 1.6, other[2]];
                        look(m_, 1.72 + p[3], to[0], to[1], to[2], dt);
                        G[id * 4] = Math.cos(m_.at) * m_.big;
                        G[id * 4 + 1] = c >= 0 || w[5] < 900 ? 0 : (1 - m_.big) * Math.sin(root.time * 0.7 + id * 1.9);
                        G[id * 4 + 2] = m_.yaw;
                        G[id * 4 + 3] = m_.up;
                    }
                    P[id * 4] = w[1];
                    P[id * 4 + 1] = w[2];
                    P[id * 4 + 2] = face;
                    P[id * 4 + 3] = hue[id];
                    for (let j = 0; j < 4; j++)
                        Q[id * 4 + j] = p[j];
                    const a_ = Math.max(0, Math.min(1, p[1])), H_ = 0.98 - 0.22 * p[0] + p[3],
                        y = (H_ + 0.16) * (1 - a_) + (2.09 + p[3]) * a_,
                        z = 0.36 * (1 - a_) + 0.25 * a_ + 0.10 * Math.sin(a_ * Math.PI), sx = Math.sin(face),
                        cz = -Math.cos(face), n = w[8] % 15, last_ = !g && n % 3 === 2;
                    // the knees give with the ball
                    const spin = Math.cos(face), sine = Math.sin(face),
                        idle_ = w[7] && c < 0 && on === 1 && w[5] > 800 && !over_ && !root.replay
                            && !(mine && (root.held || root.shot));
                    hand[id] += ((idle_ ? 1 : 0) - hand[id]) * Math.min(1, frame.frameTime * (idle_ ? 6 : 22));
                    const dr = hand[id] < 0.01 ? 0 : hand[id],
                        yb = 0.165 + 0.66 * Math.abs(Math.cos(Math.PI * (root.time * 1.55 + id * 0.37)));
                    Q[id * 4] += dr * (0.20 - 0.09 * yb);
                    M[id * 4] = dr;
                    loose[id] += ((w[7] || c >= 0 || w[5] < 700 || over_ && !win ? (over_ ? 1 : 0) : 1) - loose[id])
                        * Math.min(1, frame.frameTime * 7);
                    M[id * 4 + 1] = dr > 0 ? Math.max(0.80, yb + 0.17) : -loose[id];
                    M[id * 4 + 2] = decided || g && win && !root.replay ? 1 : 0;
                    U[id * 4 + 1] = over_ ? (win && g ? 0.55 : 0) : root.replay ? 0 : w[9] >= 3 ? (g ? 0.28 : 0.55) : 0;
                    if (w[7] && !over_ && !(mine && root.shot)) {
                        const hx = 0.25 * spin + 0.42 * sine, hz = 0.25 * sine - 0.42 * spin,
                            bx = w[1] + sx * z * (1 - dr) + hx * dr, bz = w[2] + cz * z * (1 - dr) + hz * dr,
                            gold = root.replay ? !g && root.replay.n % 3 === 2 : last_, by = y * (1 - dr) + yb * dr,
                            own = id === root.me.id || root.replay;
                        B.push(bx, by, bz, own ? (gold ? 9 : 8) : gold ? hue[id] + 0.3 : hue[id]);
                        R.push(0.5, w[2] / Math.hypot(w[1], w[2]), -w[1] / Math.hypot(w[1], w[2]), 1);
                        if (w[9] >= 3)
                            fire(bx, by, bz, bx, by + 0.55, bz, 0.75, g ? 2 + hue[id] : 0);
                    }
                    const h = at(w[1], 2.12 + p[3] + 0.45 * Math.min(1, Math.abs(p[1])), w[2]);
                    if (h) {
                        heads_[id] = h;
                        if (!root.replay && (over_ || f.phase !== root.over))
                            H.push([id, h[0], h[1], h[2]]);
                    }
                }
            const list = f.balls.map(function (b, i) {
                return [b, i];
            });
            list.sort(function (a, b) {
                return (a[0][9] ? 1 : 0) - (b[0][9] ? 1 : 0);
            });
            for (const l of list) {
                if (B.length >= 48)
                    break;
                const b = l[0], p = f.paths[l[1]] || [], n = p.length / 3;
                const own = b[0] === root.me.id || f.contest || root.replay;
                B.push(b[1], b[2], b[3], own ? (b[10] ? 9 : 8) : b[10] ? hue[b[0]] + 0.3 : hue[b[0]]);
                R.push(b[4], b[5], b[6], b[7]);
                if (!b[9] && (b[11] || b[10]) && n > 0) {
                    const j = Math.max(0, n - 4);
                    fire(b[1], b[2], b[3], p[j * 3], p[j * 3 + 1], p[j * 3 + 2], b[7],
                        b[11] ? (g ? 2 + hue[b[0]] : 0) : 1);
                }
            }
            if (!f.contest && !g && !over_ && !root.replay && f.phase !== root.counting) {
                const seen = {};
                for (let i = 0; i < f.who.length; i++) {
                    const w = f.who[i], n = f.phase === root.warm ? w[8] % 15 : w[8], s = spotOf(n);
                    if (n >= 15 || seen[s] || f.phase === root.going && i === 0 && root.watching)
                        continue;
                    seen[s] = true;
                    rack(s, 3 - n % 3 - (w[7] ? 1 : 0), B, R);
                }
            }
            const D = [];
            for (let i = 0; i < f.balls.length; i++) {
                const p = f.paths[i], n = p.length / 3, id = f.balls[i][0];
                if (f.balls[i][11] || root.replay || f.contest)
                    continue;
                for (let j = 0; j < n; j++) {
                    const s = at(p[j * 3], p[j * 3 + 1], p[j * 3 + 2]);
                    if (s)
                        D.push([s[0], s[1], s[2] * 0.055 * (0.55 + 0.45 * j / n), id, 0.25 + 0.65 * j / n]);
                }
            }

            // no name over another
            H.sort(function (a, b) {
                return b[2] - a[2];
            });
            for (let i = 1; i < H.length; i++)
                for (let j = 0; j < i; j++)
                    if (Math.abs(H[i][1] - H[j][1]) < 96 && Math.abs(H[i][2] - H[j][2]) < 31) {
                        H[i][2] = H[j][2] - 31;
                        j = -1;
                    }
            for (let i = 0; i < 4; i++)
                if (P[i * 4 + 3] < 0)
                    gait[i].on = false;
            // over their heads, over the name; whoever isn't in the picture says it from the side they are on
            for (const q of f.says) {
                const h = heads_[q[0]], tag = H.find(function (x) {
                    return x[0] === q[0];
                }), in_ = h !== undefined && h[0] > 0 && h[0] < width && h[1] > 0 && h[1] < height + 60;
                if (in_) {
                    S.push([q[0], tag ? tag[1] : h[0], (tag ? tag[2] - 29 : h[1] - 4), q[1], q[2], q[3], q[4], 0]);
                    continue;
                }
                const o = gait[q[0]], dx = o.x - eye.x, dz = o.z - eye.z,
                    side = dx * right_.x + dz * right_.z < 0 ? -1 : 1;
                S.push([q[0], side < 0 ? 0 : width, height * 0.52, q[1], q[2], q[3], q[4], side]);
            }

            // nor one over another
            S.sort(function (a, b) {
                return b[2] - a[2];
            });
            for (let i = 1; i < S.length; i++)
                for (let j = 0; j < i; j++) {
                    const a = bubbles.itemAt(S[i][0]), b = bubbles.itemAt(S[j][0]);
                    if (a && b && Math.abs(a.x + a.width / 2 - b.x - b.width / 2) < (a.width + b.width) / 2 + 6
                        && S[i][2] > S[j][2] - b.height - 10 && S[i][2] - a.height < S[j][2]) {
                        S[i][2] = S[j][2] - b.height - 10;
                        j = -1;
                    }
                }
            people = P;
            poses = Q;
            gaits = G;
            hurts = U;
            moves = M;
            balls = B;
            rolls = R;
            names = H;
            dots = D;
            says = S;
            heads = A;
            tails = T;
        }

        function r_in(f) {
            return f.balls.length > 0 && f.balls[0][8];
        }
    }

    Rectangle {
        id: flash
        anchors.fill: parent
        color: "black"
        opacity: 0

        NumberAnimation {
            id: cut
            target: flash
            property: "opacity"
            from: 1
            to: 0
            duration: 260
            easing.type: Easing.OutQuad
        }
    }

    Mood {
        // the light, the wind, a heart at the edges
        anchors.fill: parent
        court: court
        colors: root.tints
        time: root.time % 3600
        dark: root.dark
        hush: root.hush
        wind: root.blow
        blown: root.blown
        flash: root.free && root.free.twist >= 4 && root.hush > 0.5 ? (root.f.court === 1 ? 1 : 0.45) : 0
        people: root.free && root.dark > 0 ? root.f.who.map(function (w) {
            const r = root.free.rows[w[0]];
            return [w[0], w[1], w[2], r && r.out ? 0.12 : 1];
        }) : []
        beat: root.free && root.me !== null && root.free.stage === 1 && root.me.playing && !root.replay
            ? Math.min(1,
                Math.exp(-root.free.beat / 170) * Math.max(0, Math.min(0.85, (root.free.bpm - 92) / 75)) + root.rattled
                    * 0.8)
            : 0
    }

    // ==== marked on the court
    Repeater {
        // the way each ball has come, in its thrower's colour
        model: 72

        Rectangle {
            required property int index
            readonly property var q: index < court.dots.length ? court.dots[index] : null
            readonly property bool mine: q !== null && root.me !== null && q[3] === root.me.id
            visible: q !== null
            width: q ? Math.max(4, q[2] * 2) : 0
            height: width
            radius: width / 2
            x: q ? q[0] - width / 2 : 0
            y: q ? q[1] - height / 2 : 0
            color: mine ? "white" : q ? root.tints[q[3]] : "white"
            opacity: q ? q[4] * (mine ? 0.55 : 1) : 0
        }
    }

    Repeater {
        // the others' names
        // (one for each seat, kept: the list is a new one every frame, and as a model it would have every tag made anew
        // every frame)
        model: 4

        Box {
            id: name_
            required property int index
            readonly property var q: {
                for (const n of court.names)
                    if (n[0] === index)
                        return n;
                return null;
            }

            x: q ? Math.max(4, Math.min(root.width - width - 4, q[1] - width / 2)) : 0
            y: q ? q[2] - height : 0
            width: tag.implicitWidth + 20
            height: 27
            radius: height / 2
            z: 2
            // our own is filled with our colour
            fill: root.me !== null && index === root.me.id ? Qt.darker(root.tints[index], 2.1) : "#ec14121c"
            border.color: root.tints[index]
            border.width: 2
            // not over the big words
            opacity: shout.opacity > 0.05 && y + height > shout.y && y < shout.y + shout.height && x + width > shout.x
                && x < shout.x + shout.width
                ? 0
                : 1
            visible: q !== null && q[1] > -40 && q[1] < root.width + 40 && !root.filming
                && !(root.f !== null && root.f.ended && root.width < 1000)

            Text {
                id: tag
                anchors.centerIn: parent
                textFormat: Text.PlainText
                text: root.nameOf(name_.index)
                color: "white"
                font.pixelSize: 15
                font.bold: true
            }
        }
    }

    Repeater {      // what somebody says: over their head
        id: bubbles
        model: 4

        Item {
            id: bubble
            required property int index
            readonly property var q: {
                for (const s of court.says)
                    if (s[0] === index)
                        return s;
                return null;
            }

            readonly property int off: q ? q[7] : 0
            readonly property string words: !q ? "" : q[5] !== "" ? q[5] : root.sayings[q[3]] || ""
            visible: q !== null
            z: 3
            width: Math.max(saidText.width, by.visible ? by.implicitWidth : 0) + 28
            height: saidText.height + (by.visible ? 17 : 0) + 16
            x: q ? Math.max(8, Math.min(root.width - width - 8, q[1] - width / 2)) : 0
            y: q ? Math.max(8, Math.min(root.height - height - 8, q[2] - height - 8)) : 0
            opacity: q ? Math.max(0, Math.min(1, q[4] / 90, (q[6] - q[4]) / 350)) : 0
            transformOrigin: Item.Bottom
            scale: q && q[4] < 170 ? 0.7 + 0.3 * Math.sin(Math.min(1, q[4] / 170) * 2.2) / Math.sin(2.2) : 1

            Rectangle {
                x: bubble.off < 0
                    ? -5
                    : bubble.off > 0
                    ? parent.width - 9
                    : Math.max(12, Math.min(parent.width - 26, bubble.q ? bubble.q[1] - bubble.x - 7 : 0))
                y: bubble.off ? parent.height / 2 - 7 : parent.height - 9
                width: 14
                height: 14
                rotation: 45
                color: "#e6e4f0"
                border.color: root.tints[bubble.index]
                border.width: 2
            }

            Box {
                anchors.fill: parent
                radius: 15
                fill: "#f4f2fa"
                border.color: root.tints[bubble.index]
                border.width: 2
            }

            Rectangle {
                // the tail runs into the box
                visible: bubble.off === 0
                x: Math.max(12, Math.min(parent.width - 26, bubble.q ? bubble.q[1] - bubble.x - 7 : 0))
                y: parent.height - 6
                width: 14
                height: 4
                color: "#cdcbd2"
            }

            Text {
                id: by
                visible: bubble.off !== 0
                x: 14
                y: 7
                textFormat: Text.PlainText
                text: root.nameOf(bubble.index)
                color: Qt.darker(root.tints[bubble.index], 1.5)
                font.pixelSize: 12
                font.bold: true
            }

            Text {
                id: saidText
                x: 14
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 8
                width: Math.min(implicitWidth, Math.min(270, root.width * 0.42))
                wrapMode: Text.Wrap
                maximumLineCount: 5
                elide: Text.ElideRight
                textFormat: Text.PlainText
                text: bubble.words
                color: "#15151b"
                font.pixelSize: 16
                font.bold: true
            }
        }
    }

    Item {      // where you aim
        id: sight
        readonly property bool on: root.f !== null && court.ring !== null && !root.f.ended && !root.replay && !root.duel
            && root.handsOn && !root.watching && !root.through && root.f.phase !== root.counting
            && (root.free === null || root.f.phase === root.warm || root.free.stage === 1 && !root.resting)
            && (root.me.can || root.me.wait < 400)
        readonly property bool good: Math.abs(root.aim) < 0.125 && root.wind === 0
        x: court.ring ? court.ring[0] + root.aim * court.ring[2] : 0
        y: court.ring ? court.ring[1] : 0
        opacity: on ? 1 : 0

        Behavior on opacity {
            NumberAnimation {
                duration: 150
            }
        }

        Rectangle {
            x: -1
            y: -34
            width: 2
            height: 24
            color: sight.good ? "#7dffb0" : "white"
            border.color: "#40000000"
            border.width: 0
        }

        Rectangle {
            x: -7
            y: -7
            width: 14
            height: 14
            radius: 7
            color: "transparent"
            border.color: sight.good ? "#7dffb0" : "white"
            border.width: 2
        }

        // where the wind takes it
        Repeater {
            model: root.solo || root.free && root.free.stage === 1 ? Math.abs(root.wind) : 0

            Text {
                required property int index
                readonly property int to: root.wind < 0 ? -1 : 1
                x: to * (26 + 13 * index) - width / 2
                y: -height / 2 - 2
                text: to < 0 ? "‹" : "›"
                color: "#7fdcff"
                style: Text.Outline
                styleColor: "#90001828"
                font.pixelSize: 34
                font.weight: Font.Black
                opacity: 0.6 + 0.4 * Math.sin(root.time * 9 - index * 1.1)
            }
        }

        // closes in on the next beat
        Rectangle {
            readonly property real k: root.free && root.free.stage === 1
                ? Math.max(0, Math.min(1, root.free.beat * root.free.bpm / 60000))
                : 1
            readonly property real hard: root.free ? Math.max(0, Math.min(1, (root.free.bpm - 82) / 45)) : 0
            visible: root.free !== null && root.free.stage === 1 && hard > 0
            width: 2 * (15 + 34 * (1 - k))
            height: width
            radius: width / 2
            x: -width / 2
            y: -width / 2
            color: "transparent"
            antialiasing: true
            border.width: 2
            border.color: Qt.rgba(1, 0.30, 0.28, hard * (0.15 + 0.65 * k))
        }

        Rectangle {
            x: -1
            y: 10
            width: 2
            height: 24
            color: sight.good ? "#7dffb0" : "white"
        }
    }

    Repeater {
        // at the ring: who scored
        model: root.finished ? [] : root.calls

        Item {
            // (worked out: an animation here began again, for all of them, with every new call)
            id: call
            required property var modelData
            required property int index
            readonly property real age: Math.max(0, Math.min(1, (Date.now() + root.time * 0 - modelData.at) / 1500))
            // not behind the score
            x: !court.ring
                ? 0
                : modelData.mine
                ? court.ring[0]
                : Math.max(8, court.ring[0] - Math.max(96, court.ring[2] * 1.25) - width)
            width: modelData.mine ? 0 : pill.width
            readonly property real lowest: table.on && x - pill.width / 2 < table.x + table.width + 8
                ? table.y + table.height + 8 + pill.height / 2
                : atLine.on
                ? (x - pill.width / 2 < atLine.side ? atLine.under : atLine.top_) + 8 + pill.height / 2
                : pill.height / 2 + 8
            // one under the other
            y: Math.max(lowest,
                (court.ring ? court.ring[1] : 0) - (modelData.mine ? 1.75 : 0.5) * (court.ring ? court.ring[2] : 60)
                    - age * 30)
                + (modelData.mine ? 0 : index * 38)
            // a big word needs the room
            readonly property bool hidden: modelData.mine && shout.opacity > 0.05
                && Math.abs(y - shout.y - shout.height / 2) < 60
            opacity: hidden ? 0 : age < 0.75 ? 1 : Math.max(0, (1 - age) * 4)
            visible: root.f !== null && !root.f.ended && !root.filming

            // our own stands over the ring, but never over the balls left beside it
            Box {
                id: pill
                readonly property bool large: call.modelData.mine && root.width >= 800
                anchors.centerIn: parent
                anchors.horizontalCenterOffset: call.modelData.mine && bar.visible
                    ? Math.min(0, bar.x - 22 - (call.x + width / 2))
                    : 0
                width: said.implicitWidth + (large ? 36 : 28)
                height: large ? 46 : 32
                radius: height / 2
                fill: call.modelData.gold
                    ? "#8a5a00"
                    : call.modelData.good
                    ? Qt.darker(root.tints[call.modelData.id], 1.7)
                    : "#c0181820"
                border.color: call.modelData.gold
                    ? "#ffcf4d"
                    : call.modelData.hot
                    ? "#ff8a2a"
                    : root.tints[call.modelData.id]
                border.width: 2

                Text {
                    id: said
                    anchors.centerIn: parent
                    textFormat: Text.PlainText
                    text: (call.modelData.mine ? "" : root.nameOf(call.modelData.id) + "  ")
                        + (call.modelData.good || call.modelData.mine ? call.modelData.text : "missed")
                    color: "white"
                    font.pixelSize: pill.large ? 24 : call.modelData.mine ? 17 : 15
                    font.bold: true
                }
            }
        }
    }

    Chat {
        x: 16
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 158      // over the line to write in
        width: root.tight ? 210 : 290
        most: root.height < 600 ? 2 : 4
        lines: root.talk
        open: root.chatting
        time: root.time
        tone: root.mood
        z: 4
        // where the window is narrow, the round's summary, the dunks to pick and the judges come first
        readonly property bool room: root.width >= 1160
            || !(root.free && root.free.stage === 2 || root.duel
                && (root.myDunk && root.duel.stage === 0 || root.duel.stage === 2))
        enabled: root.f !== null && (root.chatting || root.replay === null && room)
        scale: enabled ? 1 : 0
    }

    // ==== the bar
    Item {
        id: bar
        // what it was, until the next ball
        readonly property var l: root.last !== null && root.charge < 0 && root.f !== null
            && Date.now() - root.last.at < 100000 && !root.me.can
            ? root.last
            : null
        readonly property var green: l !== null ? l : root.me
        width: 26
        height: Math.min(280, root.height * 0.34)
        x: Math.round((court.ring ? court.ring[0] + court.ring[2] * 1.75 : root.width / 2) + 22)
        y: Math.max(Math.round(court.ring ? court.ring[1] : root.height / 2) - height * 0.52, 0)
        visible: root.f !== null && !root.f.ended && !root.replay && !root.duel && !root.watching && !root.through
            && !root.filming && root.f.phase !== root.ready
            && (!root.free || root.f.phase === root.warm || root.free.stage === 1 && !root.resting)
            && (root.f.phase !== root.counting || l !== null)

        function up(p) {
            return height - 4 - (height - 8) * p / 1000;
        }

        Box {
            anchors.fill: parent
            radius: 10
            tone: root.mood
        }

        // by feel: nothing to see until the ball is gone
        readonly property bool blind: root.free !== null && root.free.twist === 3 && root.free.stage === 1 && l === null

        Rectangle {
            visible: bar.green !== null && !bar.blind
            x: 4
            width: parent.width - 8
            y: bar.green ? bar.up(bar.green.hi) : 0
            height: bar.green ? bar.up(bar.green.lo) - y : 0
            radius: 3
            color: "#2f9e5c"
        }

        Rectangle {
            visible: bar.green !== null && !bar.blind
            x: 4
            width: parent.width - 8
            y: bar.green ? bar.up(bar.green.cleanHi) : 0
            height: bar.green ? bar.up(bar.green.cleanLo) - y : 0
            radius: 2
            color: "#7dffb0"
        }

        Text {
            visible: bar.blind
            anchors.centerIn: parent
            text: "?"
            color: "#ff6fb0"
            font.pixelSize: 30
            font.weight: Font.Black
            scale: root.charge >= 0 ? 1.25 : 1
        }

        Rectangle {
            visible: root.charge >= 0 && !bar.blind
            x: 4
            width: parent.width - 8
            y: bar.up(Math.max(0, root.charge))
            height: parent.height - 4 - y
            radius: 4
            color: "#90ffffff"
        }

        Rectangle {
            visible: root.charge >= 0 && !bar.blind || bar.l !== null
            x: -5
            width: parent.width + 10
            height: 4
            radius: 2
            y: bar.up(root.charge >= 0 ? root.charge : bar.l ? bar.l.p : 0) - 2
            color: "white"
        }

        Text {
            visible: bar.l !== null && bar.l.why !== ""
            anchors.left: parent.right
            anchors.leftMargin: 12
            y: bar.l ? bar.up(bar.l.p) - height / 2 : 0
            text: bar.l ? bar.l.why : ""
            color: bar.l && bar.l.good ? "#7dffb0" : "white"
            font.pixelSize: 17
            font.bold: true
            style: Text.Outline
            styleColor: "#a0000000"
        }

        Row {
            // the balls left at this spot
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.top
            anchors.bottomMargin: 9
            spacing: 5

            Repeater {
                model: 3

                Rectangle {
                    required property int index
                    readonly property int gone: !root.me
                        ? 0
                        : root.free
                        ? (root.f.phase === root.warm ? 0 : root.free.cast)
                        : root.me.n % 3
                    readonly property bool golden: index === 2 && !root.free
                    visible: !root.free || index < root.free.balls
                    width: 14
                    height: 14
                    radius: 7
                    color: index < gone ? "transparent" : golden ? "#ffcf4d" : "#f08a3c"
                    border.color: index < gone ? "#70ffffff" : golden ? "#7a5200" : "#5a2a10"
                    border.width: 1.5
                }
            }
        }

        Box {
            // how many in a row
            readonly property int row: root.me ? root.me.row : 0
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: parent.bottom
            anchors.topMargin: 9
            width: rowText.implicitWidth + 20
            height: 26
            radius: 13
            visible: row >= 2 && (!root.free || root.width >= 900)
            fill: root.hot ? "#e0c23a08" : dark
            tone: root.mood
            border.color: root.hot ? "#ffb14d" : "#50ffffff"

            Text {
                id: rowText
                anchors.centerIn: parent
                text: root.hot ? (root.free ? root.me.row + " in a row" : "On fire  +1") : "2 in a row"
                color: "white"
                font.pixelSize: 13
                font.bold: true
            }
        }
    }

    // ==== the clock and the score
    Box {
        id: clock
        readonly property bool short_: root.f !== null && root.f.phase === root.going && root.f.left <= 10000
        x: table.on && !table.under && table.x + table.width > (root.width - width) / 2 - 8
            ? root.width - width - 16
            : Math.round((root.width - width) / 2)
        y: 12
        // (a finished ranked game's own time takes the clock's place)
        readonly property bool stopped: root.solo !== null && root.f.phase === root.counting
        width: 132
        height: 58
        radius: 10
        fill: short_ ? "#e0901a1a" : dark
        tone: short_ ? "#ffcf4d" : root.mood
        visible: root.f !== null && !root.duel && !root.free
            && (root.f.phase === root.going || root.f.phase === root.counting)

        Text {
            anchors.centerIn: parent
            text: root.f === null
                ? ""
                : clock.stopped
                ? ((root.solo.ms || 0) / 1000).toFixed(1)
                : clock.short_
                ? (root.f.left / 1000).toFixed(1)
                : root.clock(root.f.left)
            color: "white"
            font.pixelSize: 36
            font.bold: true
            font.features: {
                "tnum": 1
            }
        }
    }

    Wind {
        anchors.fill: parent
        visible: root.solo !== null
        wind: root.solo ? root.wind : 0
        blown: root.solo ? root.blown : 0
        time: root.time
        tight: root.tight
        shown: root.f !== null && root.f.phase === root.going && root.f.me.playing && !root.through
        // beside the clock, or where there is room under it
        readonly property bool beside: clock.x + clock.width + 10 + boxWidth + 12 < width
        boxX: beside ? clock.x + clock.width + 10 : root.tight ? table.x : clock.x + clock.width - boxWidth
        boxY: beside ? clock.y : root.tight ? table.y + table.height + 8 : clock.y + clock.height + 8
    }

    ScoreBoard {
        id: table
        readonly property bool on: root.f !== null && !root.f.ended && !root.duel && !root.free
            && (root.f.phase === root.going || root.f.phase === root.counting)
        readonly property int most: root.best(root.roster)
        readonly property bool under: x + width + 8 + 132 + 16 > root.width      // no room beside the clock
        // or it would hide the hoop
        readonly property bool compact: root.roster.length > 2 && (root.height < 700 || root.width < 1100)
        readonly property real ball: root.tight ? 7 : compact || root.width < 1200 ? 9 : 12
        readonly property real spot: ball * 3 + (root.tight ? 6 : 13)
        visible: on
        x: 16
        y: root.tight ? 92 : under ? 78 : 46
        low: root.height < 600
        tone: root.mood
        teams: root.totals
        note: root.solo
            ? (root.solo.state === "proving"
                ? "Finishing the recording… " + root.solo.proofs[0] + " of " + root.solo.proofs[1]
                : root.solo.state === "checking"
                ? "Playing it again to check it…"
                : root.solo.counts
                ? "Ranked: this one can go on the leaderboard."
                : "Offline: this one stays off the leaderboard.")
            : root.f && root.f.phase === root.counting
            ? "Counting the last balls…"
            : "The final score will be updated at the end."

        Row {
            // the five spots, ours lit
            visible: !table.compact && !root.tight
            leftPadding: 125
            spacing: 4

            Repeater {
                model: 5

                Text {
                    required property int index
                    width: table.spot
                    horizontalAlignment: Text.AlignHCenter
                    readonly property int wind: root.solo ? root.solo.winds[index] : 0
                    text: (wind < 0 ? "‹‹‹".slice(0, -wind) + " " : "") + (index + 1)
                        + (wind > 0 ? " " + "›››".slice(0, wind) : "")
                    readonly property bool now: root.me !== null && root.me.playing && root.me.spot === index
                    color: now ? "#ffcf4d" : "#a0a0b0"
                    font.pixelSize: 11
                    font.bold: now
                }
            }
        }

        Repeater {
            // (not the roster itself: it is a new list with every ball that lands, and all 60 marks would be made anew)
            model: root.roster.length

            ScoreLine {
                id: line_
                required property int index
                readonly property var p: root.roster[index] || root.nobody
                readonly property string marks: root.f && root.f.marks[p.id] || ""
                readonly property int row: {
                    if (root.f)
                        for (const w of root.f.who)
                            if (w[0] === p.id)
                                return w[9];
                    return 0;
                }

                name: p.name
                me: p.me === true
                tint: root.tints[p.id] || "white"
                points: p.score
                best: p.playing && p.score > 0 && p.score === table.most
                tight: root.tight
                low: table.low
                streak: p.playing && row >= 3 ? "×" + row : ""
                streakRoom: root.tight ? 24 : 30
                opacity: p.playing ? 1 : 0.5

                // where there is little room: only the spot they are at
                readonly property int at: Math.floor(Math.max(0, marks.replace(/[. ]+$/, "").length - 1) / 3)

                Repeater {
                    model: 5

                    Rectangle {
                        id: five
                        required property int index
                        visible: !table.compact || index === line_.at
                        width: table.spot
                        height: table.ball + 9
                        radius: 6
                        color: "#30000000"

                        Row {
                            anchors.centerIn: parent
                            spacing: root.tight ? 1 : 3

                            Repeater {
                                model: 3

                                Mark {
                                    required property int index
                                    is: line_.marks.charAt(five.index * 3 + index).trim() || "."
                                    gold: index === 2
                                    color: line_.tint
                                    size: table.ball
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    FreeThrows {
        id: atLine
        readonly property int top_: root.free && on ? (tight ? 92 : 104) : 24
        anchors.fill: parent
        g: root.free
        roster: root.roster
        court: court
        colors: root.tints
        mood: root.mood
        teams: root.teams
        totals: root.totals
        sides: root.sides
        me: root.me ? root.me.id : -1
        playing: root.me !== null && root.me.playing
        ready: root.free !== null && root.f !== null && root.f.phase === root.ready
        quiet: root.f === null || root.f.ended || root.replay !== null || root.f.phase === root.over
        time: root.time
        wind: root.wind
        blown: root.blown
        resting: root.resting
        onShout: root.heckle()
    }

    // ==== the contest
    ScoreBoard {
        // who has got what
        id: tally
        readonly property int most: root.best(root.roster)
        visible: root.duel !== null && root.f !== null && !root.f.ended && !root.replay && root.f.phase !== root.warm
        x: 16
        y: root.tight ? 92 : 46
        low: root.height < 600
        tone: root.mood
        teams: root.totals

        Repeater {
            model: root.roster.length

            ScoreLine {
                id: one_
                required property int index
                readonly property var p: root.roster[index] || root.nobody
                readonly property var got: root.duel && root.duel.scores[p.id] || []
                name: p.name
                me: p.me === true
                up: root.duel !== null && root.duel.id === p.id
                tint: root.tints[p.id] || "white"
                points: p.score
                best: p.playing && p.score > 0 && p.score === tally.most
                tight: root.tight
                low: tally.low
                opacity: p.playing ? 1 : 0.5

                Repeater {
                    model: root.duel ? root.duel.each : 0

                    Rectangle {
                        required property int index
                        readonly property var p: one_.got[index]
                        width: 32
                        height: one_.height - 8
                        radius: 6
                        color: p === undefined ? "#30000000" : p >= 45 ? "#9a6a08" : "#40ffffff"
                        border.color: "#ffcf4d"
                        border.width: p !== undefined && p >= 45 ? 1 : 0

                        Mark {
                            visible: parent.p === undefined
                            anchors.centerIn: parent
                        }

                        Text {
                            anchors.centerIn: parent
                            text: parent.p === undefined ? "" : parent.p
                            color: "white"
                            font.pixelSize: 14
                            font.bold: true
                            font.features: {
                                "tnum": 1
                            }
                        }
                    }
                }
            }
        }
    }

    Column {      // pick one
        id: menu_
        parent: root        // over the kit's mouse area, or no click gets here
        visible: root.myDunk && root.duel.stage === 0 && !root.menuOpen && !(two && root.chatting)
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 24
        spacing: 10
        readonly property bool two: root.width < 760

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: "Pick your dunk   " + (root.duel && root.duel.left ? Math.ceil(root.duel.left / 1000) : "")
            color: "white"
            font.pixelSize: 20
            font.bold: true
            style: Text.Outline
            styleColor: "#a0000000"
            font.features: {
                "tnum": 1
            }
        }

        Grid {
            columns: menu_.two ? 2 : 4
            spacing: 10

            Repeater {
                model: root.duel ? root.duel.names : []

                Box {
                    id: choice
                    required property int index
                    required property string modelData
                    readonly property bool done: root.duel !== null && root.me !== null
                        && ((root.duel.did[root.me.id] || 0) >> index & 1) === 1
                    readonly property bool sent: root.picked !== null && root.duel !== null
                        && root.picked.turn === root.duel.turn && root.picked.dunk === index
                    width: 172
                    height: 84
                    radius: 10
                    fill: sent || over_.containsMouse ? "#f03a3650" : dark
                    tone: root.mood
                    border.color: sent ? "#ffcf4d" : "#70ffffff"
                    border.width: sent ? 2 : 1
                    Accessible.role: Accessible.Button
                    Accessible.name: modelData

                    Rectangle {
                        x: 10
                        y: 10
                        width: 22
                        height: 22
                        radius: 5
                        color: "white"

                        Text {
                            anchors.centerIn: parent
                            text: choice.index + 1
                            color: "#15151b"
                            font.pixelSize: 14
                            font.bold: true
                        }
                    }

                    Text {
                        x: 40
                        y: 12
                        width: parent.width - 46
                        elide: Text.ElideRight
                        text: choice.modelData
                        color: "white"
                        font.pixelSize: 14
                        font.bold: true
                    }

                    Text {
                        x: 10
                        y: 40
                        text: (root.duel ? root.duel.counts[choice.index] : 0) + " keys, perfect: "
                            + (root.duel ? root.duel.tops[choice.index].map(function (x) {
                                return x - (choice.done ? 5 : 0);
                            }).filter(function (x, i, a) {
                                return a.indexOf(x) === i;
                            }).join("–") : "")
                        color: "#e0e0e8"
                        font.pixelSize: 13
                    }

                    Text {
                        x: 10
                        y: 60
                        text: choice.done
                            ? "shown before: −5"
                            : ["steady", "quicker", "fast", "for the brave"][choice.index]
                        color: choice.done ? "#ffb14d" : "#b0b0bc"
                        font.pixelSize: 12
                    }

                    MouseArea {
                        id: over_
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            root.pickDunk(choice.index);
                            root.forceActiveFocus();        // the arrows come next
                        }
                    }
                }
            }
        }
    }

    Item {      // the keys come along here; press each as it gets to the ring
        id: lane
        readonly property bool on: root.duel !== null && root.f !== null && root.duel.stage === 1
            && root.f.phase !== root.over && !root.replay
        readonly property real perMs: 0.24
        readonly property var glyphs: ["←", "↑", "→", "↓"]
        property int turn: -1
        property double from: 0
        property var off: []
        property var notes: []
        property var sent: null
        property real t: 0
        property var word: ({
                text: "",
                at: 0,
                good: 0
            })
        visible: on || root.duel !== null && root.duel.stage === 2 && root.duel.ms < root.duel.slam + 700
        width: Math.min(620, root.width - 32)
        height: 86
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 26

        function go() {      // once a frame: our own clock runs on from the first moment we heard of the run
            const c = root.duel;
            if (!c || c.stage < 1 || c.id === undefined || root.f.phase === root.over) {
                if (c && c.stage === 0)
                    turn = -1;
                return;
            }
            if (turn !== c.turn) {
                turn = c.turn;
                from = Date.now() - c.ms;
                off = [];
                notes = c.notes;
                sent = null;
                word = {
                    text: "",
                    at: 0,
                    good: 0
                };
            }
            if (c.stage === 1 && !root.myDunk && c.ms < c.slam)
                from += (Date.now() - c.ms - from) * 0.1;
            t = Date.now() - from;
            if (!root.myDunk) {
                off = c.hits;
                return;
            }
            while (c.turn === turn && c.hits.length > off.length)
                put(c.hits[off.length]);
            while (off.length < notes.length && t > notes[off.length][0] + 150)
                put(999);
        }

        function put(x) {
            off = off.concat([x]);
            sent = {
                turn: turn,
                off: off
            };
            const a = Math.abs(x);
            word = {
                text: a <= 45 ? "Perfect" : a <= 95 ? "Good" : a <= 150 ? (x < 0 ? "Early" : "Late") : "Missed",
                at: Date.now(),
                good: a <= 45 ? 2 : a <= 95 ? 1 : 0
            };
        }

        function hit(key) {
            if (!root.myDunk || root.duel.stage !== 1 || off.length >= notes.length)
                return;
            t = Date.now() - from;
            const n = notes[off.length], x = Math.round(t - n[0]);
            if (x < -150)
                return;
            put(key === n[1] ? x : 999);
        }

        Box {
            anchors.fill: parent
            radius: 14
            tone: root.mood
        }

        Rectangle {
            id: goal
            x: 58
            anchors.verticalCenter: parent.verticalCenter
            width: 58
            height: 58
            radius: 29
            color: "#20ffffff"
            border.width: 4
            readonly property real glow: Math.max(0, 1 - (Date.now() - lane.word.at) / 260 + lane.t * 0)
            border.color: glow > 0
                ? (lane.word.good === 2 ? "#7dffb0" : lane.word.good === 1 ? "#ffcf4d" : "#ff6a5a")
                : "white"
            scale: 1 + 0.12 * glow
        }

        Item {
            anchors.fill: parent
            anchors.margins: 3
            clip: true

            Repeater {
                model: lane.notes

                Rectangle {
                    id: beat_
                    required property int index
                    required property var modelData
                    readonly property bool gone: index < lane.off.length
                    readonly property int was: gone ? Math.abs(lane.off[index]) : 0
                    readonly property bool jump: root.duel !== null && modelData[0] === root.duel.jump
                    width: 50
                    height: 50
                    radius: 25
                    anchors.verticalCenter: parent.verticalCenter
                    x: goal.x - 3 + goal.width / 2 - width / 2
                        + (modelData[0] - lane.t) * lane.perMs * Math.min(1, lane.width / 560)
                    color: gone
                        ? (was <= 45 ? "#2f9e5c" : was <= 150 ? "#9a7a18" : "#7a2620")
                        : jump
                        ? "#2f6fd8"
                        : "#f0f0f6"
                    border.color: "white"
                    border.width: jump ? 2 : 0
                    opacity: gone ? Math.max(0, 1 - (lane.t - modelData[0]) / 420) : 1
                    scale: gone && was <= 150 ? 1 + (1 - opacity) * 0.5 : 1
                    visible: x < lane.width && opacity > 0

                    Text {
                        anchors.centerIn: parent
                        text: lane.glyphs[beat_.modelData[1]]
                        color: beat_.gone || beat_.jump ? "white" : "#15151b"
                        font.pixelSize: 28
                        font.bold: true
                    }
                }
            }
        }

        Text {
            x: goal.x + goal.width / 2 - width / 2
            anchors.bottom: parent.top
            anchors.bottomMargin: 8
            text: root.myDunk ? lane.word.text : ""
            color: lane.word.good === 2 ? "#7dffb0" : lane.word.good === 1 ? "#ffcf4d" : "white"
            font.pixelSize: 24
            font.bold: true
            style: Text.Outline
            styleColor: "#a0000000"
            opacity: Math.max(0, Math.min(1, (900 - (Date.now() - lane.word.at) + lane.t * 0) / 200))
        }

        Text {
            anchors.right: parent.right
            anchors.bottom: parent.top
            anchors.bottomMargin: 8
            textFormat: Text.PlainText
            text: root.duel && root.duel.names && root.duel.dunk !== undefined
                ? (root.myDunk ? "" : root.nameOf(root.duel.id) + ": ") + root.duel.names[root.duel.dunk]
                : ""
            color: "white"
            font.pixelSize: 18
            font.bold: true
            style: Text.Outline
            styleColor: "#a0000000"
        }
    }

    Text {      // three, two, one before the run
        id: lead
        readonly property real ms: lane.on && root.duel !== null && lane.turn === root.duel.turn ? lane.t : 9999
        readonly property real beat: ms < 0 ? 800 - (-ms) % 800 : ms
        visible: ms < 650
        anchors.horizontalCenter: parent.horizontalCenter
        y: root.width < 700 ? tally.y + tally.height : root.height * 0.045
        text: ms < 0 ? Math.max(1, Math.min(3, Math.ceil(-ms / 800))) : "Go!"
        color: ms < 0 ? "white" : "#ffcf4d"
        font.pixelSize: root.tight || root.width < 600 ? 100 : 128
        font.weight: Font.Black
        font.italic: true
        style: Text.Outline
        styleColor: "#b0000000"
        scale: 1 + 0.7 * Math.exp(-beat / 70)
        opacity: Math.min(1, beat / 50, (ms < 0 ? 800 - beat : 650 - beat) / 200)
    }

    Column {      // the judges
        id: judges
        readonly property bool small: root.width < 680
        readonly property var cards: root.duel && root.duel.stage === 2 && root.duel.cards || []
        visible: cards.length > 0 && root.f !== null && root.f.phase !== root.over
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 30
        spacing: 12
        readonly property bool all: root.duel !== null && root.duel.points !== null && root.duel.points !== undefined

        Row {
            spacing: root.width < 460 ? 5 : judges.small ? 8 : 14
            anchors.horizontalCenter: parent.horizontalCenter

            Repeater {
                model: 5

                Box {
                    id: card_
                    required property int index
                    readonly property bool shown: index < judges.cards.length
                    readonly property int p: shown ? judges.cards[index] : 0
                    width: root.width < 460 ? 54 : judges.small ? 62 : 78
                    height: judges.small ? 78 : 98
                    radius: 8
                    fill: shown ? (p === 10 ? "#ffcf4d" : "white") : "#e0202030"
                    border.color: shown ? "#30000000" : "#60ffffff"
                    border.width: 1
                    transform: Scale {
                        origin.x: card_.width / 2
                        xScale: card_.shown ? 1 : 0.94

                        Behavior on xScale {
                            NumberAnimation {
                                from: 0
                                duration: 150
                            }
                        }
                    }

                    Text {
                        anchors.centerIn: parent
                        visible: card_.shown
                        text: card_.p
                        color: "#15151b"
                        font.pixelSize: judges.small ? 38 : 50
                        font.bold: true
                    }
                }
            }

            Text {
                anchors.verticalCenter: parent.verticalCenter
                leftPadding: judges.small ? 6 : 12
                width: judges.small ? 84 : 124
                opacity: judges.all ? 1 : 0
                text: judges.all ? root.duel.points : "0"
                color: judges.all && root.duel.points >= 45 ? "#ffcf4d" : "white"
                font.pixelSize: judges.small ? 58 : 84
                font.bold: true
                style: Text.Outline
                styleColor: "#a0000000"
                scale: judges.all ? 1 : 0.5

                Behavior on scale {
                    NumberAnimation {
                        duration: 220
                        easing.type: Easing.OutBack
                    }
                }
            }
        }
    }

    // ==== in words
    Row {
        // the first seconds: what to do, below the players
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 14
        spacing: 14
        visible: root.keysShown && root.handsOn && !root.tight && !(root.free && (atLine.low || root.free.stage === 1))
            && !(root.duel && (lane.visible || menu_.visible || judges.visible))

        Repeater {
            model: root.hints

            Row {
                id: hint
                required property var modelData
                spacing: 6

                Box {
                    width: hk.implicitWidth + 14
                    height: 25
                    radius: 6
                    tone: root.mood

                    Text {
                        id: hk
                        anchors.centerIn: parent
                        text: hint.modelData[0]
                        color: "white"
                        font.pixelSize: 12
                        font.bold: true
                    }
                }

                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: hint.modelData[1]
                    color: "white"
                    font.pixelSize: 13
                    font.bold: true
                    style: Text.Outline
                    styleColor: "#b0000000"
                }
            }
        }
    }

    Box {
        readonly property string says: root.f === null || root.me === null || root.f.ended || root.replay
            ? ""
            : root.duel
            ? (root.f.phase === root.warm
                ? "Warming up. The contest starts when somebody joins."
                : root.watching
                ? "You're in the next contest. Watch this one."
                : "")
            : root.free
            ? (root.f.phase === root.warm
                ? "Warming up at the line. The challenge starts when somebody joins."
                : root.watching
                ? "You're in the next game. Watch this one."
                : root.free.stage === 1 && root.free.rows[root.me.id] && root.free.rows[root.me.id].out
                ? "A shootout for first place. You watch this one."
                : "")
            : root.f.phase === root.warm
            ? "Warming up. The game starts when somebody joins."
            : root.watching
            ? "You're in the next game. Watch this one."
            : root.through && root.f.phase === root.going && !root.solo
            ? "All 15 thrown. Waiting for the others."
            : ""
        anchors.horizontalCenter: parent.horizontalCenter
        y: root.f !== null && root.f.phase === root.warm
            ? 24
            : root.free
            ? atLine.top_ + 10
            : table.on && table.x + table.width > (root.width - width) / 2 - 8
            ? table.y + table.height + 8
            : 82
        width: Math.min(root.width - 32, sayText.implicitWidth + 32)
        height: 34
        radius: 17
        tone: root.mood
        visible: says !== ""

        Text {
            id: sayText
            anchors.centerIn: parent
            width: Math.min(implicitWidth, root.width - 60)
            elide: Text.ElideRight
            text: parent.says
            color: "white"
            font.pixelSize: 14
        }
    }

    Column {
        anchors.horizontalCenter: parent.horizontalCenter
        y: root.height * 0.10
        spacing: 0
        visible: root.f !== null && root.f.phase === root.ready && !root.free

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: "Get ready"
            color: "white"
            font.pixelSize: 26
            font.bold: true
            style: Text.Outline
            styleColor: "#90000000"
        }

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: root.f ? Math.max(1, Math.ceil(root.f.left / 1000)) : ""
            color: "white"
            font.pixelSize: 92
            font.bold: true
            style: Text.Outline
            styleColor: "#90000000"
        }
    }

    Text {
        id: shout
        // beside whoever is about to dunk, not over the face
        readonly property bool aside: root.duel !== null && root.duel.stage === 0 && root.width >= 900
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.horizontalCenterOffset: aside ? root.width * 0.17 : 0
        y: root.free
            ? root.height * 0.30
            : root.duel && root.width < 900
            ? tally.y + tally.height + 26
            : root.height * 0.13
        color: "white"
        font.pixelSize: root.tight || root.width < 600 ? 44 : 58
        font.bold: true
        opacity: 0
        visible: !root.filming && atLine.said[0] === ""
        style: Text.Outline
        styleColor: "#90000000"
    }

    SequentialAnimation {
        id: shouting

        PropertyAction {
            target: shout
            property: "opacity"
            value: 1
        }

        PauseAnimation {
            duration: 700
        }

        NumberAnimation {
            target: shout
            property: "opacity"
            to: 0
            duration: 350
        }
    }

    Box {
        // behind the final score, for bright courts
        tone: root.mood
        visible: final_.visible
        x: final_.x - 26
        y: final_.y - 8
        width: final_.width + 52
        height: final_.height + 14
        radius: 16
        opacity: 0.86
    }

    Column {
        // over the panel (Ending.qml)
        id: final_
        readonly property bool low: root.height < 600
        anchors.horizontalCenter: parent.horizontalCenter
        y: Math.max(low ? 6 : 20, root.height * 0.5 - 150 - 32 * root.roster.length - height)
        visible: root.f !== null && root.f.ended && !root.menuOpen

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: "Final score" + (root.teams ? ", Fire against Storm" : "")
            color: "white"
            font.pixelSize: 22
            font.bold: true
            style: Text.Outline
            styleColor: "#90000000"
        }

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: root.teams ? root.total(0) + " : " + root.total(1) : root.roster.filter(function (p) {
                return p.playing;
            }).map(function (p) {
                return p.score;
            }).join(" : ")
            color: "white"
            font.pixelSize: final_.low ? 44 : 64
            font.bold: true
            style: Text.Outline
            styleColor: "#90000000"
        }

        Text {
            readonly property var best: root.roster.filter(function (p) {
                return p.playing;
            })
            visible: root.teams ? root.total(0) === root.total(1) : best.length > 1 && best[0].score === best[1].score
            anchors.horizontalCenter: parent.horizontalCenter
            text: root.free
                ? "Level after every shootout: more clean ones win."
                : root.duel
                ? "Level on points: the better best dunk wins."
                : "Level on points: whoever was through sooner wins."
            color: "white"
            font.pixelSize: 14
            font.bold: true
            style: Text.Outline
            styleColor: "#90000000"
        }
    }

    Column {      // … and how it went, below them
        id: sums
        readonly property var t: root.f && root.f.me.playing && root.f.tally[root.f.me.id] || null
        readonly property var d: root.duel && root.me && root.duel.scores[root.me.id] || null
        anchors.horizontalCenter: parent.horizontalCenter
        y: Math.min(root.height - height - 8,
            Math.max(root.height * 0.5 + 90 + 32 * root.roster.length, ending.y + ending.height + 12))
        spacing: 6
        visible: root.f !== null && root.f.ended && !root.menuOpen && t !== null

        Box {
            visible: root.newBest
            anchors.horizontalCenter: parent.horizontalCenter
            width: bestText.implicitWidth + 28
            height: 32
            radius: 16
            fill: "#8a5a00"
            border.color: "#ffcf4d"
            border.width: 2

            Text {
                id: bestText
                anchors.centerIn: parent
                text: root.duel
                    ? "Your best dunk yet: " + root.kept.dunk
                    : root.free
                    ? "Your best challenge yet"
                    : "New best in " + (root.f ? root.f.seconds : 0) + " s"
                color: "white"
                font.pixelSize: 15
                font.bold: true
            }
        }

        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 8

            Repeater {
                model: root.free && root.me && root.free.rows[root.me.id]
                    ? [[root.free.rows[root.me.id].total, "in"], [root.free.rows[root.me.id].clean, "clean"],
                        [root.free.rows[root.me.id].perfect, "times 3 of 3"], [root.peak, "top pulse"]]
                    : root.duel
                    ? (sums.d || []).map(function (p, i) {
                    return [p, "dunk " + (i + 1)];
                })
                    : sums.t
                    ? [[sums.t[0] + " of 15", "in"], [sums.t[1], "clean"], [sums.t[3] + " of 5", "gold"],
                        [sums.t[2], "in a row"]]
                    : []

                Fact {
                    required property var modelData
                    value: modelData[0]
                    what: modelData[1]
                    tight: root.tight
                    tone: root.mood
                }
            }
        }
    }

    Item {
        // the last ball once more
        anchors.fill: parent
        visible: root.replay !== null && !root.menuOpen
        readonly property int bars: Math.round(root.height * 0.10)

        Rectangle {
            width: parent.width
            height: parent.bars
            color: "black"
        }

        Rectangle {
            anchors.bottom: parent.bottom
            width: parent.width
            height: parent.bars
            color: "black"
        }

        Box {
            x: 18
            y: parent.bars + 14
            width: again.implicitWidth + 24
            height: 30
            radius: 6
            tone: root.mood

            Text {
                id: again
                anchors.centerIn: parent
                text: "Replay"
                color: "white"
                font.pixelSize: 15
                font.bold: true
            }
        }

        Text {
            anchors.right: parent.right
            anchors.rightMargin: 18
            y: parent.bars + 20
            text: "Click or Space to skip"
            color: "white"
            font.pixelSize: 14
            font.bold: true
            style: Text.Outline
            styleColor: "#a0000000"
        }

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            y: (parent.bars - height) / 2
            textFormat: Text.PlainText
            text: root.replay
                ? (root.replay.id === root.me.id ? "Your" : root.nameOf(root.replay.id) + "'s")
                    + (root.duel
                        ? " " + root.duel.names[root.replay.dunk].toLowerCase() + ", " + root.replay.points + " points"
                        : !root.free && root.replay.n % 3 === 2
                        ? " last gold ball"
                        : " last basket")
                : ""
            color: "white"
            font.pixelSize: 18
            font.bold: true
        }

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            y: parent.height - (parent.bars + height) / 2
            textFormat: Text.PlainText
            text: root.roster.length
                ? (root.roster[0].me ? root.youWin : root.roster[0].name + " " + root.wins) + "   "
                    + (root.teams
                        ? root.total(root.roster[0].side) + " : " + root.total(1 - root.roster[0].side)
                        : root.roster.filter(function (p) {
                    return p.playing;
                }).map(function (p) {
                    return p.score;
                }).join(" : ")) : ""
            color: "white"
            font.pixelSize: 22
            font.bold: true
        }
    }

    Repeater {
        // paper, for whoever has won
        model: root.front && root.f !== null && root.f.phase === root.over && root.roster.length > 0
            && root.roster[0].me && (root.f.ended || root.replay !== null && root.replay.fly > 1)
            ? 70
            : 0

        Rectangle {
            required property int index
            property real y0: -20
            readonly property real s: 0.6 + index * 0.618 % 0.8
            x: ((index * 0.381966 + Math.sin(root.time * 1.3 + index) * 0.02) % 1) * root.width
            y: y0
            width: 9
            height: 6 + 6 * Math.abs(Math.sin(root.time * 5 * s + index))
            rotation: index * 47 + root.time * 160 * s
            color: ["#ffcf4d", "#ff5a4d", "#4d9bff", "#5dd66a", "white"][index % 5]

            SequentialAnimation on y0 {
                loops: Animation.Infinite

                PauseAnimation {
                    duration: index * 53 % 1900
                }

                NumberAnimation {
                    from: -20
                    to: root.height + 20
                    duration: 3600 / s
                }
            }
        }
    }

    Repeater {
        // snow: it's that time of year
        model: root.festive && root.f !== null && court.court === 0 && !root.replay ? 40 : 0

        Rectangle {
            required property int index
            readonly property real s: 2.5 + index * 7 % 4
            readonly property real t: root.time * (0.04 + s * 0.012) + index * 0.618
            x: ((index * 0.381966 + Math.sin(root.time * 0.6 + index) * 0.012) % 1) * root.width
            y: (t % 1) * (root.height + 20) - 10
            width: s
            height: s
            radius: s / 2
            color: "white"
            opacity: 0.6
        }
    }
}
