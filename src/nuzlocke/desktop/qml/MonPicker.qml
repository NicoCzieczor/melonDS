// PokéHub Emu – Pokémon wählen: gewählt als Zeile (Sprite, Name, Typen, „Ändern“), sonst Suche mit Trefferliste.
// Hat das Pokémon Formen mit eigenen Werten, gibt es darunter eine Form-Auswahl.
import QtQuick
import QtQuick.Controls.Material
import QtQuick.Layouts
import PokeHub

ColumnLayout {
    id: picker
    property int speciesId: 0
    property int form: -1
    property string placeholder: "Welches Pokémon? Name oder Nummer"
    property bool picking: speciesId === 0
    signal chosen(int id)
    signal formChosen(int form)

    readonly property var info: speciesId > 0 ? Hub.speciesDetail(speciesId, form) : null
    readonly property var matches: picking ? Hub.searchSpecies(search.text).slice(0, 6) : []

    Layout.fillWidth: true
    spacing: 8

    function choose(id) {
        picking = false
        search.clear()
        chosen(id)
    }

    // gewählt
    RowLayout {
        Layout.fillWidth: true
        visible: !picker.picking && picker.info !== null
        spacing: 12
        Image {
            Layout.preferredWidth: 64
            Layout.preferredHeight: 64
            source: picker.info ? Theme.spriteUrl(picker.info.sprite) : ""
            asynchronous: true
            smooth: false
            fillMode: Image.PreserveAspectFit
        }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4
            Label {
                Layout.fillWidth: true
                text: picker.info ? picker.info.name : ""
                font.pixelSize: 18
                font.weight: Font.Black
                color: Theme.text
                elide: Text.ElideRight
            }
            Row {
                spacing: 6
                Repeater {
                    model: picker.info ? picker.info.types : []
                    TypeChip {
                        required property var modelData
                        small: true
                        enabled: false
                        typeId: modelData
                        text: Hub.types[modelData] ? Hub.types[modelData].de : ""
                    }
                }
            }
        }
        AbstractButton {
            id: change
            Layout.alignment: Qt.AlignTop
            implicitHeight: 32
            leftPadding: 14
            rightPadding: 14
            focusPolicy: Qt.NoFocus
            hoverEnabled: true
            text: "Ändern"
            onClicked: { picker.picking = true; search.forceActiveFocus() }
            background: Rectangle { radius: 16; color: change.hovered ? Theme.surfaceHover : Theme.surface }
            contentItem: Label {
                text: change.text
                font.pixelSize: 13
                font.weight: Font.Bold
                color: Theme.accent
                verticalAlignment: Text.AlignVCenter
            }
        }
    }

    Picker {
        Layout.fillWidth: true
        visible: !picker.picking && picker.info !== null && picker.info.forms.length > 0
        label: "Form"
        options: picker.info ? picker.info.forms.map(f => ({ value: f.index, text: f.name })) : []
        current: picker.form
        onPicked: (value) => picker.formChosen(value)
    }

    // suchen
    Rectangle {
        Layout.fillWidth: true
        visible: picker.picking
        implicitHeight: 46
        radius: 23
        color: Theme.surface
        border.width: search.activeFocus ? 2 : 1
        border.color: search.activeFocus ? Theme.accent : Theme.line
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 16
            anchors.rightMargin: 12
            spacing: 8
            Label { text: "⌕"; font.pixelSize: 20; color: Theme.muted }
            TextField {
                id: search
                Layout.fillWidth: true
                // Platzhalter nur bei leerem Feld (sonst schiebt Material ihn nach oben und schneidet ihn ab)
                placeholderText: text === "" ? picker.placeholder : ""
                background: null
                font.pixelSize: 15
                selectByMouse: true
                Keys.onReturnPressed: if (picker.matches.length > 0) picker.choose(picker.matches[0].id)
            }
            Label {
                visible: picker.speciesId > 0
                text: "Abbrechen"
                font.pixelSize: 12
                font.weight: Font.Bold
                color: Theme.muted
                MouseArea {
                    anchors.fill: parent
                    anchors.margins: -8
                    cursorShape: Qt.PointingHandCursor
                    onClicked: { picker.picking = false; search.clear() }
                }
            }
        }
    }
    Repeater {
        model: picker.matches
        ItemDelegate {
            id: hit
            required property var modelData
            Layout.fillWidth: true
            implicitHeight: 46
            leftPadding: 8
            rightPadding: 8
            onClicked: picker.choose(modelData.id)
            background: Rectangle { radius: 10; color: hit.hovered || hit.down ? Theme.surfaceHover : "transparent" }
            contentItem: RowLayout {
                spacing: 10
                Item {
                    Layout.preferredWidth: 40
                    Layout.preferredHeight: 40
                    clip: true
                    Image {
                        anchors.fill: parent
                        source: Theme.spriteUrl(hit.modelData.id)
                        asynchronous: true
                        smooth: true
                        mipmap: true
                        fillMode: Image.PreserveAspectFit
                    }
                }
                Label {
                    text: "#" + String(hit.modelData.id).padStart(3, "0")
                    font.pixelSize: 12
                    font.family: "Consolas"
                    color: Theme.muted
                }
                Label {
                    Layout.fillWidth: true
                    text: hit.modelData.name
                    font.pixelSize: 15
                    font.weight: Font.DemiBold
                    color: Theme.text
                    elide: Text.ElideRight
                }
            }
        }
    }
}
