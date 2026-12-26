import QtQuick

// The last few things people wrote, and who came and went. It is there while something is new, and longer while
// writing.
Box {
    id: chat
    // [{name, color, text, at}], the newest last. Without a name: somebody came or went
    property var lines: []
    property bool open: false
    property real time: 0
    property int most: 4
    readonly property real age: lines.length ? time - lines[lines.length - 1].at : 1000
    readonly property var shown: lines.slice(open ? -2 * most : -most)
    visible: opacity > 0.01 && shown.length > 0
    opacity: open ? 1 : Math.max(0, Math.min(1, (11 - age) / 1.5))
    height: list.height + 18
    rim: 0.35

    Column {
        id: list
        x: 12
        y: 9
        width: parent.width - 24
        spacing: 5

        Repeater {
            model: chat.shown.length

            Item {
                id: line
                required property int index
                readonly property var is: chat.shown[index] || ({
                        name: "",
                        color: "white",
                        text: "",
                        at: 0
                    })
                width: list.width
                height: words.height

                Text {
                    id: who
                    width: Math.min(implicitWidth, parent.width * 0.4)
                    elide: Text.ElideRight
                    textFormat: Text.PlainText
                    text: line.is.name
                    color: line.is.color
                    font.pixelSize: 13
                    font.bold: true
                }

                Text {
                    id: words
                    x: line.is.name === "" ? 0 : who.width + 8
                    width: parent.width - x
                    wrapMode: Text.Wrap
                    maximumLineCount: chat.open ? 4 : 2
                    elide: Text.ElideRight
                    textFormat: Text.PlainText
                    text: line.is.text
                    color: line.is.name === "" ? "#a8a8b8" : "white"
                    font.pixelSize: 13
                }
            }
        }
    }
}
