// PokéHub Emu – Umschalter aus einem Stück (Formen, Attacken-Reiter): gewählter Teil in Akzentfarbe, alles deckend.
// options: [{ value, text }], current: gewählter value. fill: true = volle Breite mit gleich breiten Teilen.
import QtQuick
import QtQuick.Controls.Material

Rectangle {
    id: seg
    property var options: []
    property var current
    property bool fill: false
    signal picked(var value)

    implicitHeight: 38
    implicitWidth: fill ? 0 : row.implicitWidth + 8
    radius: height / 2
    color: Theme.surface
    border.color: Theme.line

    Row {
        id: row
        x: 4
        y: 4
        width: seg.fill ? seg.width - 8 : implicitWidth
        Repeater {
            model: seg.options
            AbstractButton {
                id: part
                required property var modelData
                readonly property bool on: modelData.value === seg.current
                width: seg.fill ? row.width / Math.max(1, seg.options.length) : Math.max(96, label.implicitWidth + 28)
                height: seg.height - 8
                hoverEnabled: true
                focusPolicy: Qt.NoFocus
                onClicked: seg.picked(modelData.value)
                background: Rectangle {
                    radius: height / 2
                    color: part.on ? Theme.accent : part.hovered ? Theme.surfaceHover : Theme.surface
                    Behavior on color { ColorAnimation { duration: 120 } }
                }
                contentItem: Label {
                    id: label
                    text: part.modelData.text
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                    font.pixelSize: 13
                    font.weight: Font.Bold
                    color: part.on ? Theme.accentText : Theme.muted
                }
            }
        }
    }
}
