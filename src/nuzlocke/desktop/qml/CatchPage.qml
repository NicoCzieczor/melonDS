// PokéHub Emu – Fangrate (Vorlage: Hub Catchrate/). Gen-4-Formel exakt wie im Spiel, gerechnet in nuzlocke-core
// (Hub.catchChances, geprüft gegen den Hub-Code). Oben Pokémon, darunter die Kampflage, unten alle Bälle nach Chance.
import QtQuick
import QtQuick.Controls.Material
import QtQuick.Layouts
import PokeHub

Page {
    id: page
    title: "Fangrate"
    background: Rectangle { color: Theme.bg }

    property int speciesId: 0
    property real hp: 100
    property bool falseSwipe: false
    property string status: "none"      // none, sleep (Schlaf/Eis), other (Paralyse/Gift/Brand)
    property int level: 20
    property int turn: 1
    property bool firstTurn: false
    property bool dark: false
    property bool diving: false
    property bool caught: false
    property bool showSpecial: false
    property bool picking: speciesId === 0
    property alias query: search.text

    readonly property var mon: speciesId > 0 ? Hub.speciesDetail(speciesId, -1) : null
    readonly property var result: speciesId > 0 ? Hub.catchChances({
        species: speciesId, level: level, hp: hp, falseSwipe: falseSwipe, status: status,
        firstTurn: firstTurn, dark: dark, diving: diving, caught: caught, turn: turn }) : null
    // nach Chance sortiert, bei Gleichstand in Spiel-Reihenfolge (die JS-Sortierung in QML ist nicht stabil)
    readonly property var balls: result ? result.balls.map((b, i) => Object.assign({ order: i }, b))
                                          .sort((a, b) => (b.probability - a.probability) || (a.order - b.order)) : []
    readonly property var matches: picking ? Hub.searchSpecies(search.text).slice(0, 8) : []

    function choose(id) {
        speciesId = id
        picking = false
        search.clear()
    }
    function pct(p) {
        if (p >= 1) return "100 %"
        if (p < 0.001) return "< 0,1 %"
        return (p * 100).toFixed(1).replace(".", ",") + " %"
    }
    function throwsText(p, n) {
        if (p >= 1) return "sicher"
        if (n < 0) return "unmöglich"
        return n === 1 ? "1 Wurf für 90 %" : n + " Würfe für 90 %"
    }

    Flickable {
        anchors.fill: parent
        contentHeight: col.implicitHeight + 2 * Theme.pad
        boundsBehavior: Flickable.StopAtBounds
        ScrollIndicator.vertical: ScrollIndicator { }

        ColumnLayout {
            id: col
            x: Theme.pad
            y: Theme.pad
            width: parent.width - 2 * Theme.pad
            spacing: Theme.gap

            // ── Pokémon ──
            Card {
                kicker: "Pokémon"

                // gewählt
                RowLayout {
                    Layout.fillWidth: true
                    visible: !page.picking && page.mon !== null
                    spacing: 12
                    Image {
                        Layout.preferredWidth: 80
                        Layout.preferredHeight: 80
                        source: page.mon ? Theme.spriteUrl(page.mon.sprite) : ""
                        asynchronous: true
                        smooth: false
                        fillMode: Image.PreserveAspectFit
                    }
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 4
                        Label {
                            Layout.fillWidth: true
                            text: page.mon ? page.mon.name : ""
                            font.pixelSize: 20
                            font.weight: Font.Black
                            color: Theme.text
                            elide: Text.ElideRight
                        }
                        Label {
                            text: page.mon ? "#" + String(page.speciesId).padStart(3, "0") + "  ·  Fangrate " + page.mon.catchRate : ""
                            font.pixelSize: 13
                            color: Theme.muted
                        }
                        Row {
                            spacing: 6
                            Repeater {
                                model: page.mon ? page.mon.types : []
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
                        onClicked: { page.picking = true; search.forceActiveFocus() }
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

                // suchen
                Rectangle {
                    Layout.fillWidth: true
                    visible: page.picking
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
                            placeholderText: text === "" ? "Welches Pokémon? Name oder Nummer" : ""
                            background: null
                            font.pixelSize: 15
                            selectByMouse: true
                            Keys.onReturnPressed: if (page.matches.length > 0) page.choose(page.matches[0].id)
                        }
                    }
                }
                Repeater {
                    model: page.matches
                    ItemDelegate {
                        id: hit
                        required property var modelData
                        Layout.fillWidth: true
                        implicitHeight: 48
                        leftPadding: 8
                        rightPadding: 8
                        onClicked: page.choose(modelData.id)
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

            // ── Kampf ──
            Card {
                kicker: "Kampf"
                visible: page.speciesId > 0

                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        Layout.fillWidth: true
                        text: "KP des Gegners"
                        font.pixelSize: 13
                        font.weight: Font.Bold
                        color: Theme.muted
                    }
                    Label {
                        text: page.falseSwipe ? "1 KP" : Math.round(page.hp) + " %"
                        font.pixelSize: 18
                        font.weight: Font.Black
                        color: page.falseSwipe ? Theme.hpColor(1) : Theme.hpColor(page.hp)
                    }
                }
                Slider {
                    id: hpSlider
                    Layout.fillWidth: true
                    from: 1
                    to: 100
                    stepSize: 1
                    value: page.hp
                    enabled: !page.falseSwipe
                    onMoved: page.hp = value
                    background: Rectangle {
                        x: hpSlider.leftPadding
                        y: hpSlider.topPadding + hpSlider.availableHeight / 2 - height / 2
                        width: hpSlider.availableWidth
                        height: 8
                        radius: 4
                        color: Theme.surface
                        Rectangle {
                            width: hpSlider.visualPosition * parent.width
                            height: parent.height
                            radius: 4
                            color: page.falseSwipe ? Theme.line : Theme.hpColor(page.hp)
                        }
                    }
                    handle: Rectangle {
                        x: hpSlider.leftPadding + hpSlider.visualPosition * (hpSlider.availableWidth - width)
                        y: hpSlider.topPadding + hpSlider.availableHeight / 2 - height / 2
                        width: 22
                        height: 22
                        radius: 11
                        color: page.falseSwipe ? Theme.line : "#ffffff"
                    }
                }
                Label {
                    Layout.topMargin: -8
                    text: page.result ? "≈ " + (page.falseSwipe ? 1 : Math.max(1, Math.round(page.result.maxHp * page.hp / 100)))
                                        + " von " + page.result.maxHp + " KP (geschätzt aus Level und Basis-KP)" : ""
                    font.pixelSize: 11
                    color: Theme.muted
                }
                Toggle {
                    label: "Trugschlag"
                    hint: "Gegner hat genau 1 KP"
                    checked: page.falseSwipe
                    onToggled: page.falseSwipe = checked
                }

                Label {
                    Layout.topMargin: 4
                    text: "Status"
                    font.pixelSize: 13
                    font.weight: Font.Bold
                    color: Theme.muted
                }
                Segmented {
                    Layout.fillWidth: true
                    fill: true
                    options: [{ value: "none", text: "Keiner" }, { value: "sleep", text: "Schlaf · Eis" },
                              { value: "other", text: "Para · Gift · Brand" }]
                    current: page.status
                    onPicked: (value) => page.status = value
                }

                RowLayout {
                    Layout.fillWidth: true
                    Layout.topMargin: 4
                    spacing: 8
                    Stepper {
                        label: "Level"
                        value: page.level
                        from: 1
                        to: 100
                        onEdited: (v) => page.level = v
                    }
                    Stepper {
                        label: "Runde"
                        value: page.turn
                        from: 1
                        to: 99
                        onEdited: (v) => page.turn = v
                    }
                }

                // Besondere Bälle – Bedingungen hinter einem Aufklapper (Nico: Optionen nicht alle offen zeigen)
                AbstractButton {
                    id: more
                    Layout.fillWidth: true
                    implicitHeight: 40
                    focusPolicy: Qt.NoFocus
                    hoverEnabled: true
                    onClicked: page.showSpecial = !page.showSpecial
                    background: null
                    contentItem: RowLayout {
                        Label {
                            Layout.fillWidth: true
                            text: "Besondere Bälle"
                            font.pixelSize: 13
                            font.weight: Font.Bold
                            color: more.hovered ? Theme.text : Theme.muted
                        }
                        Label {
                            text: page.showSpecial ? "▴" : "▾"
                            font.pixelSize: 14
                            color: Theme.muted
                        }
                    }
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    visible: page.showSpecial
                    spacing: 6
                    Toggle { label: "Erste Runde"; hint: "Flottball ×4"; checked: page.firstTurn; onToggled: page.firstTurn = checked }
                    Toggle { label: "Nachts oder in einer Höhle"; hint: "Finsterball ×3,5"; checked: page.dark; onToggled: page.dark = checked }
                    Toggle { label: "Surfen, Angeln oder unter Wasser"; hint: "Tauchball ×3,5"; checked: page.diving; onToggled: page.diving = checked }
                    Toggle { label: "Schon einmal gefangen"; hint: "Wiederball ×3"; checked: page.caught; onToggled: page.caught = checked }
                }
            }

            // ── Bälle ──
            Card {
                kicker: "Bälle"
                sub: "Chance pro Wurf"
                visible: page.speciesId > 0
                Repeater {
                    model: page.balls
                    ColumnLayout {
                        id: ballRow
                        required property var modelData
                        required property int index
                        Layout.fillWidth: true
                        spacing: 6
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 10
                            Image {
                                Layout.preferredWidth: 32
                                Layout.preferredHeight: 32
                                source: Theme.itemSpriteUrl(ballRow.modelData.key)
                                asynchronous: true
                                smooth: false
                                fillMode: Image.PreserveAspectFit
                            }
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 0
                                Label {
                                    Layout.fillWidth: true
                                    text: ballRow.modelData.name
                                    font.pixelSize: 14
                                    font.weight: Font.Bold
                                    color: Theme.text
                                    elide: Text.ElideRight
                                }
                                Label {
                                    Layout.fillWidth: true
                                    visible: text !== ""
                                    text: ballRow.modelData.note
                                    font.pixelSize: 11
                                    color: Theme.muted
                                    wrapMode: Text.WordWrap
                                }
                            }
                            ColumnLayout {
                                spacing: 0
                                Label {
                                    Layout.alignment: Qt.AlignRight
                                    text: page.pct(ballRow.modelData.probability)
                                    font.pixelSize: 16
                                    font.weight: Font.Black
                                    color: Theme.probColor(ballRow.modelData.probability)
                                }
                                Label {
                                    Layout.alignment: Qt.AlignRight
                                    text: page.throwsText(ballRow.modelData.probability, ballRow.modelData.throws)
                                    font.pixelSize: 11
                                    color: Theme.muted
                                }
                            }
                        }
                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: 4
                            radius: 2
                            color: Theme.surface
                            Rectangle {
                                width: parent.width * Math.min(1, ballRow.modelData.probability)
                                height: parent.height
                                radius: 2
                                color: Theme.probColor(ballRow.modelData.probability)
                            }
                        }
                    }
                }
            }
        }
    }
}
