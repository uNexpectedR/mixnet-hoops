import QtQuick

// The place around the hoop (court/scene.frag). Nothing in it moves, so it is painted only when the camera has moved:
// one ray a pixel on the way, and once it stands, `fine` pictures of two rays each, one every third frame, laid over
// each other to one smooth one.
Item {
    id: p
    // over: how much larger than itself it is shown
    property int court: 0
    property bool racks: true
    property matrix4x4 cam
    property int fine: 6
    property real scale_: 1
    property real rough: 0.6
    property bool still: false
    property real over: 1
    property int passes: 1
    readonly property alias status: first.status
    onCamChanged: p.passes = 1
    onCourtChanged: p.passes = 1
    onRacksChanged: p.passes = 1
    onStillChanged: {
        p.settled = false;
        if (p.still)
            rest.restart();
        else
            rest.stop();
    }
    Component.onCompleted: if (p.still)
        p.settled = true
    // not at every short stop
    property bool settled: false
    onSettledChanged: p.passes = 1

    Timer {
        id: rest
        interval: 90
        onTriggered: p.settled = p.still
    }

    // each is a slow frame: not all in a row
    FrameAnimation {
        property int n: 0
        running: p.visible && p.settled && p.passes < p.fine
        onTriggered: if (++n % 3 === 0)
            p.passes++
    }

    layer.enabled: true
    layer.smooth: true
    layer.textureSize: p.over > 1
        ? Qt.size(Math.round(p.width * p.over * Screen.devicePixelRatio),
            Math.round(p.height * p.over * Screen.devicePixelRatio))
        : Qt.size(0, 0)

    component Pass: ShaderEffect {
        property real part: 1
        width: Math.max(32, Math.round(p.width * p.scale_ * part))
        height: Math.max(24, Math.round(p.height * p.scale_ * part))
        transformOrigin: Item.TopLeft
        scale: p.width / width
        layer.enabled: true
        layer.smooth: true
        blending: false
        fragmentShader: "scene.frag.qsb"
        property real court: p.court
        property real rays: 2
        property real first: 0
        property real racks: p.racks ? 1 : 0
        property matrix4x4 cam: p.cam
    }

    Pass {
        part: p.rough
        rays: 1
        opacity: p.settled ? 0 : 1
    }      // on the way: coarser, nobody can tell

    Pass {
        id: first
        opacity: p.settled ? 1 : 0
        onStatusChanged: if (status === ShaderEffect.Error)
            console.warn("court shader: " + log)
    }

    // kept: a new one costs a slow frame
    Repeater {
        model: p.fine - 1

        Pass {
            required property int index
            readonly property bool on: p.settled && index < p.passes - 1
            first: 2 * (index + 1)
            opacity: on ? 1 / (index + 2) : 0
        }
    }
}
