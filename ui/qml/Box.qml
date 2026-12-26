import QtQuick

// A box over the court: a dark fill that is lighter at the top, a rim in `tone`, a line of light and a soft shadow.
Rectangle {
    id: box
    property color tone: "#a8a0c0"
    property real rim: 0.5      // how strong the rim is
    readonly property color dark: Qt.rgba(0.045 + 0.05 * tone.r, 0.04 + 0.05 * tone.g, 0.06 + 0.05 * tone.b, 0.88)
    property color fill: dark

    function lit(by, k) {
        return Qt.rgba(Math.min(1, fill.r * k + by), Math.min(1, fill.g * k + by), Math.min(1, fill.b * k + by),
            fill.a);
    }

    radius: 12
    border.color: Qt.rgba(tone.r, tone.g, tone.b, rim)
    gradient: Gradient {
        GradientStop {
            position: 0
            color: box.lit(0.07, 1)
        }

        GradientStop {
            position: 1
            color: box.lit(0, 0.84)
        }
    }

    Rectangle {
        // the shadow
        z: -1
        x: -2
        y: 1
        width: parent.width + 4
        height: parent.height + 4
        radius: parent.radius + 2
        color: "#30000000"
    }

    Rectangle {
        // the light along the top
        x: parent.radius
        y: parent.border.width
        width: Math.max(0, parent.width - 2 * parent.radius)
        height: 1
        color: "#30ffffff"
    }
}
