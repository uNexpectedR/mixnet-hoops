import QtQuick
import "Joints.js" as Joints

// The court: the place (Place.qml) and over it what moves (court/play.frag). `eye` looks at `target`. at() says where a
// spot on the court is on the screen, so names and marks can be put there.
Item {
    id: v
    property vector3d eye: Qt.vector3d(0, 4.7, 15.9)
    property vector3d target: Qt.vector3d(0, 2.15, 0)
    property real zoom: 1
    property int court: 0
    property real time: 0
    property bool festive: false
    property real net: 0
    property real bent: 0
    property real buzz: 0
    property real glow: 0
    property int detail: 1
    property real sharp: 1
    property bool still: true
    // The camera floats and breathes by moving the finished picture, so the place needn't be painted again: over: how
    // much larger it is painted than shown, grow: nearer for a moment, floatX, floatY: aside, in widths and heights.
    // rest: the eye stands
    property real over: 1
    property real grow: 1
    property real floatX: 0
    property real floatY: 0
    property bool rest: false
    property real here: -1
    property color mine: "#f28d3c"
    property vector4d pop: Qt.vector4d(9, 0, 0, 0)
    property var people: []       // 4 x [x z facing colour]
    property var poses: []        // 4 x [knees arms stride jump]
    property var gaits: []        // 4 x [the stride's other half, weight on one side, head turned, head up]
    property var balls: []        // 12 x [x y z colour]
    property var rolls: []        // 12 x [over, about x, about z, there]
    // the dunker: [right hand x y z weight, left hand …, legs drawn up left right, lean, id]
    property bool racks: true
    property var flier: null
    property real crack: -1
    property var hurts: []        // 4 x [hit, burning, -, down on the knees]
    // 4 x [dribbling, the hand's height, flexing, who they look like: 0 1 men, 2 3 women]
    property var moves: []
    property var shirts: []       // 4 names, for the backs
    property var heads: []        // 8 x [x y z strength]: what burns or shimmers; above 1 a fireball
    property var tails: []        // 8 x [x y z whose: 0 fire, 1 golden, 2-5 a player's]
    property var blasts: []       // 4 x [x y z, s since]
    property var blastOf: []      // 4 x [size, whose, any number, -]
    // the ring burns; embers in the air
    property real fury: court === 4 ? 0.35 : 0
    property real rage: 0

    readonly property vector3d ahead: target.minus(eye).normalized()
    readonly property vector3d right_: Qt.vector3d(-ahead.z, 0, ahead.x).normalized()
    readonly property vector3d up: right_.crossProduct(ahead)
    // half the view: always from the feet to above the hoop, and a tall window sees enough of the sides
    readonly property real tan: Math.max(0.335 * aspect, 0.40) * zoom
    readonly property real aspect: width / Math.max(1, height)

    // -> [x, y, pixels a metre], or null behind us
    function at(x, y, z) {
        const dx = x - eye.x, dy = y - eye.y, dz = z - eye.z, d = dx * ahead.x + dy * ahead.y + dz * ahead.z;
        if (d < 0.2)
            return null;
        const k = width / 2 / tan / d * grow;
        return [width * (0.5 + floatX) + (dx * right_.x + dz * right_.z) * k,
            height * (0.5 + floatY) - (dx * up.x + dy * up.y + dz * up.z) * k, k];
    }

    function m(a, o, empty) {     // four vectors as the columns of a matrix
        const g = function (i) {
            const x = a[o + i];
            return x === undefined ? (i % 4 === 3 ? empty : 0) : x;
        };
        return Qt.matrix4x4(g(0), g(4), g(8), g(12), g(1), g(5), g(9), g(13), g(2), g(6), g(10), g(14), g(3), g(7),
            g(11), g(15));
    }

    function view(t) {
        return Qt.matrix4x4(eye.x, right_.x, up.x, ahead.x, eye.y, right_.y, up.y, ahead.y, eye.z, right_.z, up.z,
            ahead.z, tan * over, aspect, t, festive ? 1 : 0);
    }

    Item {      // the names as a picture, a row each
        id: sewn
        width: 256
        height: 276
        visible: false

        Repeater {
            model: 4

            Text {
                required property int index
                readonly property real fit: 246 / Math.max(1, implicitWidth)
                anchors.horizontalCenter: parent.horizontalCenter
                y: (index + 0.5) * 69 - height / 2
                textFormat: Text.PlainText
                text: (v.shirts[index] || "").toUpperCase()
                color: "white"
                font.pixelSize: 74
                font.weight: Font.Black
                transform: Scale {
                    origin.x: implicitWidth / 2
                    origin.y: height / 2
                    xScale: Math.min(1, fit)
                    yScale: Math.min(1, Math.max(0.62, fit * 2.6))
                }
            }
        }
    }

    ShaderEffectSource {
        id: sewn_
        sourceItem: sewn
        textureSize: Qt.size(512, 552)
        mipmap: true
        smooth: true
        visible: false
        width: 1
        height: 1
    }

    Item {      // the numbers, side by side: white, on a dark rim
        id: digits
        width: 512
        height: 160
        visible: false

        Repeater {
            model: ["7", "3", "5", "9"]

            Text {
                required property int index
                required property string modelData
                width: 128
                height: 160
                x: index * 128
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                text: modelData
                color: "white"
                style: Text.Outline
                styleColor: "black"
                font.pixelSize: 158
                font.weight: Font.Black
            }
        }
    }

    ShaderEffectSource {
        id: digits_
        sourceItem: digits
        textureSize: Qt.size(1024, 320)
        mipmap: true
        smooth: true
        visible: false
        width: 1
        height: 1
    }

    // the four players: their points and the order of these (court/bodies/photo) are numbers, not pictures, so nothing may
    // smooth them; and their paint
    Image {
        id: player1_
        source: "player.png"
        smooth: false
        visible: false
    }

    Image {
        id: paint1_
        source: "player-paint.png"
        mipmap: true
        visible: false
    }

    Image {
        id: player2_
        source: "player2.png"
        smooth: false
        visible: false
    }

    Image {
        id: paint2_
        source: "player2-paint.png"
        mipmap: true
        visible: false
    }

    Image {
        id: player3_
        source: "player3.png"
        smooth: false
        visible: false
    }

    Image {
        id: paint3_
        source: "player3-paint.png"
        mipmap: true
        visible: false
    }

    Image {
        id: player4_
        source: "player4.png"
        smooth: false
        visible: false
    }

    Image {
        id: paint4_
        source: "player4-paint.png"
        mipmap: true
        visible: false
    }

    readonly property var players: [
        {points: player1_, paint: paint1_, rows: 64, strip: 31854},
        {points: player2_, paint: paint2_, rows: 63, strip: 31724},
        {points: player3_, paint: paint3_, rows: 64, strip: 31878},
        {points: player4_, paint: paint4_, rows: 64, strip: 31806}]
    readonly property var joints: Joints.all(people, poses, gaits, hurts, moves, flier, time % 3600)

    component Crew: Item {      // the players that are models, painted by themselves first
        id: crew
        property bool away: false      // not how they look but how far they are
        width: fx.width
        height: fx.height
        visible: false

        Repeater {
            model: 4

            ShaderEffect {
                required property int index
                anchors.fill: parent
                // nobody there: next to nothing to work out. (Not `visible`: what is hidden while its parent is stays
                // so.)
                readonly property bool there: (v.people[index * 4 + 3] ?? -1) > -0.5
                readonly property var body_: v.players[Math.max(0, Math.min(3, Math.round(v.moves[index * 4 + 3] || 0)))]
                blending: false
                supportsAtlasTextures: false
                vertexShader: "folk.vert.qsb"
                fragmentShader: "folk.frag.qsb"
                mesh: GridMesh {
                    resolution: there ? Qt.size(1, body_.strip) : Qt.size(1, 1)
                }
                property var bodies: body_.points
                property var player: body_.points
                property var paint: body_.paint
                property var names: sewn_
                property var numbers: digits_
                property var folk: body_.paint
                property var folds: body_.paint
                property var sides: body_.paint
                property size size: Qt.size(width, height)
                property real court: v.court
                property real who: index
                property real look: Math.round(v.moves[index * 4 + 3] || 0)
                property real female: look > 1 ? 1 : 0
                property real model: body_.rows
                property real rows: body_.strip + 1
                property real far_: crew.away ? 1 : 0
                property matrix4x4 cam: fx.cam
                property matrix4x4 pA: fx.pA
                property matrix4x4 pB: fx.pB
                property matrix4x4 pC: fx.pC
                property matrix4x4 pD: fx.pD
                property matrix4x4 hA: fx.hA
                property matrix4x4 hB: fx.hB
                property matrix4x4 hC: fx.hC
                property matrix4x4 hD: fx.hD
                property matrix4x4 xA: fx.xA
                property matrix4x4 xB: fx.xB
                property matrix4x4 jPel: v.m(v.joints[0], 0, 0)
                property matrix4x4 jChe: v.m(v.joints[1], 0, 0)
                property matrix4x4 jHea: v.m(v.joints[2], 0, 0)
                property matrix4x4 jHL: v.m(v.joints[3], 0, 0)
                property matrix4x4 jHR: v.m(v.joints[4], 0, 0)
                property matrix4x4 jKL: v.m(v.joints[5], 0, 0)
                property matrix4x4 jKR: v.m(v.joints[6], 0, 0)
                property matrix4x4 jFL: v.m(v.joints[7], 0, 0)
                property matrix4x4 jFR: v.m(v.joints[8], 0, 0)
                property matrix4x4 jSL: v.m(v.joints[9], 0, 0)
                property matrix4x4 jSR: v.m(v.joints[10], 0, 0)
                property matrix4x4 jEL: v.m(v.joints[11], 0, 0)
                property matrix4x4 jER: v.m(v.joints[12], 0, 0)
                property matrix4x4 jAL: v.m(v.joints[13], 0, 0)
                property matrix4x4 jAR: v.m(v.joints[14], 0, 0)
                property matrix4x4 jDL: v.m(v.joints[15], 0, 0)
                property matrix4x4 jDR: v.m(v.joints[16], 0, 0)
                onStatusChanged: if (status === ShaderEffect.Error)
                    console.warn("people shader: " + log)
            }
        }
    }

    Crew {
        id: crew
    }

    Crew {
        id: crewFar
        away: true
    }

    ShaderEffectSource {
        id: crew_
        sourceItem: crew
        samples: v.detail > 0 ? 4 : 2
        smooth: false
        visible: false
        width: 1
        height: 1
    }

    ShaderEffectSource {
        id: crewFar_
        sourceItem: crewFar
        smooth: false
        visible: false
        width: 1
        height: 1
    }

    Item {
        id: picture
        anchors.fill: parent
        transform: [
            Scale {
                origin.x: picture.width / 2
                origin.y: picture.height / 2
                xScale: v.over * v.grow
                yScale: xScale
            },
            Translate {
                x: v.floatX * v.width
                y: v.floatY * v.height
            }
        ]

        Place {
            id: place
            anchors.fill: parent
            over: v.over
            court: v.court
            cam: v.view(v.court === 2 && !v.still ? v.time % 3600 : 0)
            racks: v.racks
            still: v.still || v.rest && v.court !== 2
            rough: 0.30 + 0.55 * v.sharp
            fine: v.detail > 0 ? 6 : 1
            scale_: v.sharp < 0.55 ? 0.7 : v.over
        }

        ShaderEffect {
            id: fx
            width: Math.max(64, Math.round(v.width * v.sharp))
            height: Math.max(48, Math.round(v.height * v.sharp))
            transformOrigin: Item.TopLeft
            scale: v.width / width
            layer.enabled: v.sharp < 0.99
            layer.smooth: true
            fragmentShader: "play.frag.qsb"
            property var names: sewn_
            property var numbers: digits_
            property var crew: crew_
            property var crewFar: crewFar_
            property real court: v.court
            property real detail: v.detail
            property real net: v.net
            property real here: v.here
            property real bent: v.bent
            property real buzz: v.buzz
            property real glow: v.glow
            property vector4d pop: v.pop
            property vector4d mine: Qt.vector4d(Math.pow(v.mine.r, 2.2), Math.pow(v.mine.g, 2.2),
                Math.pow(v.mine.b, 2.2), 1)
            property matrix4x4 cam: v.view(v.time % 3600)
            property matrix4x4 pA: v.m(v.people, 0, -1)
            property matrix4x4 pB: v.m(v.poses, 0, 0)
            property matrix4x4 pE: v.m(v.gaits, 0, 0)
            readonly property var j: v.joints
            property matrix4x4 jPel: v.m(j[0], 0, 0)
            property matrix4x4 jChe: v.m(j[1], 0, 0)
            property matrix4x4 jHea: v.m(j[2], 0, 0)
            property matrix4x4 jHL: v.m(j[3], 0, 0)
            property matrix4x4 jHR: v.m(j[4], 0, 0)
            property matrix4x4 jKL: v.m(j[5], 0, 0)
            property matrix4x4 jKR: v.m(j[6], 0, 0)
            property matrix4x4 jFL: v.m(j[7], 0, 0)
            property matrix4x4 jFR: v.m(j[8], 0, 0)
            property matrix4x4 jSL: v.m(j[9], 0, 0)
            property matrix4x4 jSR: v.m(j[10], 0, 0)
            property matrix4x4 jEL: v.m(j[11], 0, 0)
            property matrix4x4 jER: v.m(j[12], 0, 0)
            property matrix4x4 jAL: v.m(j[13], 0, 0)
            property matrix4x4 jAR: v.m(j[14], 0, 0)
            property matrix4x4 jDL: v.m(j[15], 0, 0)
            property matrix4x4 jDR: v.m(j[16], 0, 0)
            property matrix4x4 jNL: v.m(j[17], 0, 0)
            property matrix4x4 jNR: v.m(j[18], 0, 0)
            property matrix4x4 jTL: v.m(j[19], 0, 0)
            property matrix4x4 jTR: v.m(j[20], 0, 0)
            property matrix4x4 bA: v.m(v.balls, 0, -1)
            property matrix4x4 bB: v.m(v.balls, 16, -1)
            property matrix4x4 bC: v.m(v.balls, 32, -1)
            property matrix4x4 rA: v.m(v.rolls, 0, 0)
            property matrix4x4 rB: v.m(v.rolls, 16, 0)
            property matrix4x4 rC: v.m(v.rolls, 32, 0)
            readonly property var fl: v.flier || [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -1]
            property vector4d armR: Qt.vector4d(fl[0], fl[1], fl[2], fl[3])
            property vector4d armL: Qt.vector4d(fl[4], fl[5], fl[6], fl[7])
            property vector4d legs: Qt.vector4d(fl[8], fl[9], fl[10], fl[11])
            property real crack: v.crack
            property matrix4x4 hA: v.m(v.heads, 0, 0)
            property matrix4x4 hB: v.m(v.tails, 0, 0)
            property matrix4x4 hC: v.m(v.heads, 16, 0)
            property matrix4x4 hD: v.m(v.tails, 16, 0)
            property matrix4x4 pC: v.m(v.hurts, 0, 0)
            property matrix4x4 pD: v.m(v.moves, 0, 0)
            property matrix4x4 xA: v.m(v.blasts, 0, -1)
            property matrix4x4 xB: v.m(v.blastOf, 0, 0)
            property real fury: v.fury
            property real rage: v.rage
            onStatusChanged: if (status === ShaderEffect.Error)
                console.warn("court shader: " + log)
        }
    }

    readonly property int shaderStatus: place.status === ShaderEffect.Error ? place.status : fx.status
}
