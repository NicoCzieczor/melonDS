// PokéHub Emu – Auswahlliste im PokéHub-Stil (deckend, rund, kleiner Pfeil).
// options: [{ value, text }], current: gewählter value. label: kleine Beschriftung links im Feld (optional).
import QtQuick
import QtQuick.Controls.Material

ComboBox {
    id: box
    property var options: []
    property var current
    property string label
    signal picked(var value)

    model: options.map(o => o.text)
    currentIndex: Math.max(0, options.findIndex(o => o.value === current))
    onActivated: (i) => picked(options[i].value)

    implicitHeight: 44
    hoverEnabled: true
    focusPolicy: Qt.NoFocus
    Material.background: Theme.surface
    Material.foreground: Theme.text
    font.pixelSize: 13
    font.weight: Font.Bold

    background: Rectangle {
        radius: 12
        color: box.hovered || box.popup.visible ? Theme.surfaceHover : Theme.surface
        border.color: box.popup.visible ? Theme.accent : Theme.surface
    }
    contentItem: Column {
        leftPadding: 14
        rightPadding: 30
        topPadding: box.label ? 5 : 0
        spacing: 0
        Label {
            visible: box.label !== ""
            text: box.label
            font.pixelSize: 10
            font.weight: Font.Bold
            font.capitalization: Font.AllUppercase
            font.letterSpacing: 0.6
            color: Theme.muted
        }
        Label {
            width: box.width - 44
            height: box.label ? implicitHeight : box.height
            text: box.displayText
            font: box.font
            color: Theme.text
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
        }
    }
    indicator: Label {
        x: box.width - width - 14
        anchors.verticalCenter: parent.verticalCenter
        text: "▾"
        font.pixelSize: 14
        color: Theme.muted
    }
}
