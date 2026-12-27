import QtQuick
import QtQuick.Layouts
import Logos.Theme
import Logos.Controls

// Who's playing: a name, and one of four players. They stand on the court as they will in a game; whoever is chosen
// glows, and turns round to show the name on the shirt while it is written. The arrow keys choose, and typing goes to
// the name.
Rectangle {
    id: w
    property int look: 0
    property alias name: field.text
    property int court: 4
    property bool festive: false
    property real time: 0
    property bool first: true
    property bool front: true
    property bool goes: false
    signal done
    readonly property alias picture: stage

    function begin(n) {
        field.text = n;
        turned = n === "" ? 0 : 1;
        if (w.visible)
            w.pick(w.look);
    }

    function pick(i) {
        w.look = (i + 4) % 4;
        all.itemAt(w.look).forceActiveFocus();
    }

    property real turned: 0      // 1: the chosen one shows their back
    property var heat: [0, 0, 0, 0]
    color: "#120806"

    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
        onWheel: function (e) {
            e.accepted = true;
        }
    }

    FrameAnimation {
        running: w.visible && w.front && Qt.application.state === Qt.ApplicationActive
        onTriggered: {
            const dt = Math.min(0.1, frameTime);
            w.time += dt;
            const back = field.textInput.activeFocus && field.text.trim() !== "" ? 1 : 0;
            w.turned += (back - w.turned) * (1 - Math.exp(-dt * 7));
            w.heat = w.heat.map(function (x, i) {
                return x + ((i === w.look ? 1 : 0) - x) * (1 - Math.exp(-dt * 8));
            });
            stage.stand();
        }
    }

    Court {
        id: stage
        anchors.fill: parent
        court: w.court
        time: w.time
        festive: w.festive
        racks: false
        still: false
        fury: 0.5
        rage: 0.5
        // (there before the first beat, too: it only beats in front)
        readonly property real wide: Math.max(1, 1.16 / aspect)
        onWideChanged: stand()
        Component.onCompleted: stand()
        // room for the name above and the button below
        eye: Qt.vector3d(0.55 * Math.sin(w.time * 0.38), 1.40 + 0.10 * Math.sin(w.time * 0.53),
            7.0 + 5.6 * wide + 0.15 * Math.sin(w.time * 0.29))
        target: Qt.vector3d(0, height < 560 ? 0.72 : 0.90, 7.0)
        zoom: height < 560 ? 1.10 : 0.98
        shirts: [0, 1, 2, 3].map(function (i) {
            return i === w.look ? field.text.trim() || "Peer 1" : "";
        })

        function stand() {
            const P = [], Q = [], M = [], U = [], G = [];
            for (let i = 0; i < 4; i++) {
                const h = w.heat[i], b = Math.sin(w.time * 2.1 + i * 1.7);
                P.push(place(i), 7 + 0.35 * h, Math.PI * (1 - h * w.turned), 0);
                Q.push(0.10 + 0.05 * b, 0, 0, 0);
                G.push(0, Math.sin(w.time * 0.7 + i * 1.9), (1 - h) * 0.5 * Math.sin(w.time * 0.43 + i * 2.2),
                    0.06 * h);
                M.push(0, -1, h * (1 - w.turned) > 0.5 ? Math.min(1, (h * (1 - w.turned) - 0.5) * 2) : 0, i);
                U.push(0, (1.05 + 0.20 * Math.sin(w.time * 3.2)) * h, 0, 0);
            }
            people = P;
            poses = Q;
            moves = M;
            hurts = U;
            gaits = G;
        }

        function place(i) {
            return (i - 1.5) * 0.98;
        }
    }

    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: 190
        gradient: Gradient {
            GradientStop {
                position: 0
                color: "#e6100604"
            }

            GradientStop {
                position: 1
                color: "#00100604"
            }
        }
    }

    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: 170
        gradient: Gradient {
            GradientStop {
                position: 0
                color: "#00100604"
            }

            GradientStop {
                position: 1
                color: "#e6100604"
            }
        }
    }

    Repeater {
        id: all
        // a player each, to click
        model: 4

        Item {
            id: one
            required property int index
            readonly property bool on: w.look === index
            readonly property var feet: {
                stage.width;
                stage.height;
                stage.eye;
                return stage.at(stage.place(index), 0, 7 + 0.35 * w.heat[index]) || [0, 0, 1];
            }

            width: feet[2] * 0.94
            height: feet[2] * 2.15
            x: feet[0] - width / 2
            y: feet[1] - height + 16
            activeFocusOnTab: true
            Accessible.role: Accessible.RadioButton
            Accessible.name: "Player " + (index + 1)
            Accessible.checked: on
            Accessible.onPressAction: w.look = index
            Keys.onSpacePressed: w.look = index
            Keys.onReturnPressed: w.done()
            Keys.onLeftPressed: w.pick(w.look - 1)
            Keys.onRightPressed: w.pick(w.look + 1)
            Keys.onPressed: function (e) {
                if (e.text > " " && e.text !== "\x7f" && !(e.modifiers & (Qt.ControlModifier | Qt.MetaModifier))) {
                    field.textInput.forceActiveFocus();
                    field.textInput.insert(field.textInput.length, e.text);
                    e.accepted = true;
                }
            }

            Rectangle {
                // lit under whoever is chosen
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.top: parent.bottom
                anchors.topMargin: 12
                width: Math.min(70, one.width) * (0.5 + 0.3 * w.heat[one.index])
                height: one.activeFocus ? 10 : 8
                radius: height / 2
                color: one.on ? "#ff5a1f" : over.containsMouse ? "#c0ff9060" : "#50ffffff"
                border.color: one.activeFocus ? "white" : "#ffd060"
                border.width: one.activeFocus ? 2 : one.on ? 1 : 0
            }

            MouseArea {
                id: over
                anchors.fill: parent
                anchors.bottomMargin: -30
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: w.pick(one.index)
            }
        }
    }

    Column {
        anchors.horizontalCenter: parent.horizontalCenter
        y: Math.max(12, Math.min(26, w.height * 0.03))
        spacing: 10

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: "Who's playing?"
            color: "white"
            font.pixelSize: w.height < 540 ? 22 : 28
            font.weight: Font.Black
            font.italic: true
        }

        LogosTextField {
            id: field
            anchors.horizontalCenter: parent.horizontalCenter
            width: Math.min(320, w.width - 40)
            placeholderText: "Your name (optional)"
            Keys.onUpPressed: w.pick(w.look)
            Keys.onDownPressed: w.pick(w.look)
            Component.onCompleted: {
                if (textInput.maximumLength !== undefined)
                    textInput.maximumLength = 20;
            }

            textInput.onAccepted: w.done()
        }
    }

    LogosButton {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: Math.max(10, Math.min(24, w.height * 0.03))
        width: Math.min(260, w.width - 40)
        text: w.goes ? "Let's play" : w.first ? "Continue" : "Done"
        variant: LogosButton.Variant.Primary
        onClicked: w.done()
    }
}
