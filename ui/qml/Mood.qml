import QtQuick

// Light and weather over a court (court/mood.frag): lights out but for the ring and a beam on everybody at the line,
// wind, the edges closing in.
ShaderEffect {
    id: md
    // people: [[seat, x, z, lit 0-1], …] on the court
    property var court: null
    property var people: []
    property var colors: []
    property real dark: 0
    property real hush: 0
    property real beat: 0
    property real wind: 0
    property real blown: 0
    property real time: 0
    property real flash: 0
    property vector4d size: Qt.vector4d(width, height, 0, 0)
    readonly property var hoop: court && visible ? court.at(0, 3.05, 0) : null
    property vector4d ring: hoop ? Qt.vector4d(hoop[0], hoop[1], hoop[2], 1) : Qt.vector4d(-999, -999, 1, 0)
    readonly property var stand: {
        const a = [];
        if (court && visible && dark > 0.004)
            for (const q of people) {
                const h = court.at(q[1], 0, q[2]);
                if (h)
                    a.push([h[0], h[1], h[2], q[3], q[0]]);
            }
        return a;
    }

    function four(f) {
        const v = [];
        for (let i = 0; i < 4; i++) {
            const r = i < stand.length ? f(stand[i]) : [0, 0, 1, 0];
            v.push(r);
        }
        return Qt.matrix4x4(v[0][0], v[1][0], v[2][0], v[3][0], v[0][1], v[1][1], v[2][1], v[3][1], v[0][2], v[1][2],
            v[2][2], v[3][2], v[0][3], v[1][3], v[2][3], v[3][3]);
    }

    property matrix4x4 who: four(function (q) {
        return [q[0], q[1], q[2], q[3]];
    })
    property matrix4x4 tint: four(function (q) {
        const c = Qt.color(md.colors[q[4]] || "white");
        return [c.r, c.g, c.b, 1];
    })
    visible: dark > 0.004 || hush > 0.004 || beat > 0.004 || Math.abs(wind) > 0.05 || flash > 0.01
    blending: true
    fragmentShader: "mood.frag.qsb"
    onStatusChanged: if (status === ShaderEffect.Error)
        console.warn("mood shader: " + log)
}
