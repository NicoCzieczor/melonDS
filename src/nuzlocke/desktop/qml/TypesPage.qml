// PokéHub Emu – Typen-Seite (Vorlage: Hub Typrechner/). Gen 4 = Platin: kein Fee-Typ, Stahl widersteht Geist und Unlicht.
// Drei Felder: Angriff, Verteidiger, 2. Typ. Angetippte Typen füllen das gerade aktive Feld.
// Die Rechnung macht nuzlocke-core (über Hub.*), hier wird nur angezeigt.
import QtQuick
import QtQuick.Controls.Material
import QtQuick.Layouts
import PokeHub

Page {
    id: page
    title: "Typen"
    background: Rectangle { color: Theme.bg }

    property int atk: -1
    property int def1: -1
    property int def2: -1
    property string active: "def1"   // Feld, das der nächste angetippte Typ füllt: "atk", "def1", "def2"

    readonly property var types: Hub.types
    readonly property bool hasAtk: atk >= 0
    readonly property bool hasDef: def1 >= 0
    readonly property var defense: hasDef ? Hub.defenseProfile(def1, def2) : ({})
    readonly property var offense: hasAtk ? Hub.offenseProfile(atk) : ({})
    readonly property real matchup: hasAtk && hasDef ? Hub.effectiveness(atk, def1, def2) : -1
    readonly property var examples: hasDef ? Hub.speciesWithTypes(def1, def2) : []

    function typeName(t) { return t >= 0 && t < types.length ? types[t].de : "" }
    function defName() { return typeName(def1) + (def2 >= 0 ? " / " + typeName(def2) : "") }
    function multText(m) { return m >= 4 ? "×4" : m >= 2 ? "×2" : m >= 1 ? "×1" : m >= 0.5 ? "×½" : m > 0 ? "×¼" : "×0" }
    function multColor(m) { return m > 1 ? Theme.strong : m === 1 ? Theme.text : m > 0 ? Theme.weak : Theme.muted }
    function matchupText(m) {
        return m >= 4 ? "Extrem effektiv" : m >= 2 ? "Sehr effektiv" : m >= 1 ? "Neutral"
             : m >= 0.5 ? "Nicht sehr effektiv" : m > 0 ? "Kaum wirksam" : "Keine Wirkung"
    }
    function roleName(r) { return r === "atk" ? "Angriff" : r === "def1" ? "Verteidiger" : "2. Typ" }

    function pick(t) {
        if (active === "atk") {
            atk = (atk === t) ? -1 : t
            if (atk >= 0 && def1 < 0)
                active = "def1"
            return
        }
        // Verteidiger: schon gewählten Typ antippen = wieder abwählen (2. Typ rückt nach)
        if (t === def1) { def1 = def2; def2 = -1; active = "def1"; return }
        if (t === def2) { def2 = -1; return }
        if (active === "def1" || def1 < 0) {
            def1 = t
            if (def2 < 0)
                active = "def2"
        } else {
            def2 = t
        }
    }
    function clearSlot(role) {
        if (role === "atk") atk = -1
        else if (role === "def1") { def1 = def2; def2 = -1 }
        else def2 = -1
        active = role === "def2" && def1 < 0 ? "def1" : role
    }
    function clearAll() { atk = -1; def1 = -1; def2 = -1; active = "def1" }
    function badgeFor(t) {
        let b = ""
        if (t === atk) b += "A"
        if (t === def1 || t === def2) b += "V"
        return b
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

            // ── Auswahlfelder ──
            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                Slot { role: "atk"; typeId: page.atk; placeholder: "Typ wählen" }
                Slot { role: "def1"; typeId: page.def1; placeholder: "Typ wählen" }
                Slot { role: "def2"; typeId: page.def2; placeholder: "optional" }
            }

            RowLayout {
                Layout.fillWidth: true
                Label {
                    Layout.fillWidth: true
                    text: "Typ für <b>" + page.roleName(page.active) + "</b> antippen"
                    textFormat: Text.StyledText
                    font.pixelSize: 13
                    color: Theme.muted
                }
                Button {
                    flat: true
                    visible: page.hasAtk || page.hasDef
                    text: "Leeren"
                    font.pixelSize: 13
                    Material.foreground: Theme.muted
                    onClicked: page.clearAll()
                }
            }

            // ── Alle Typen ──
            GridLayout {
                Layout.fillWidth: true
                columns: 4
                columnSpacing: 8
                rowSpacing: 8
                Repeater {
                    model: page.types
                    TypeChip {
                        required property var modelData
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        typeId: modelData.id
                        text: modelData.de
                        selected: badge !== ""
                        badge: page.badgeFor(modelData.id)
                        onClicked: page.pick(modelData.id)
                    }
                }
            }

            // ── Ergebnis: Angriff gegen Verteidiger ──
            Card {
                visible: page.matchup >= 0
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 14
                    Label {
                        text: page.multText(page.matchup)
                        font.pixelSize: 34
                        font.weight: Font.Bold
                        color: page.multColor(page.matchup)
                    }
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2
                        Label {
                            Layout.fillWidth: true
                            text: page.matchupText(page.matchup)
                            font.pixelSize: 17
                            font.weight: Font.DemiBold
                            color: Theme.text
                        }
                        Label {
                            Layout.fillWidth: true
                            text: page.typeName(page.atk) + "-Attacken gegen " + page.defName()
                            font.pixelSize: 13
                            color: Theme.muted
                            wrapMode: Text.WordWrap
                        }
                    }
                }
            }

            // ── Verteidiger ──
            Card {
                visible: page.hasDef
                heading: page.defName() + " verteidigt"
                sub: "Gegen Attacken jedes Typs"
                GroupRow { mult: 4; label: "Doppelt schwach"; list: page.defense.x4 || [] }
                GroupRow { mult: 2; label: "Schwach"; list: page.defense.x2 || [] }
                GroupRow { mult: 0.5; label: "Resistent"; list: page.defense.x05 || [] }
                GroupRow { mult: 0.25; label: "Doppelt resistent"; list: page.defense.x025 || [] }
                GroupRow { mult: 0; label: "Immun"; list: page.defense.x0 || [] }
            }

            // ── Angreifer ──
            Card {
                visible: page.hasAtk
                heading: page.typeName(page.atk) + "-Attacken"
                sub: "Gegen einzelne Typen"
                GroupRow { mult: 2; label: "Sehr effektiv"; list: page.offense.x2 || [] }
                GroupRow { mult: 0.5; label: "Nicht sehr effektiv"; list: page.offense.x05 || [] }
                GroupRow { mult: 0; label: "Keine Wirkung"; list: page.offense.x0 || [] }
            }

            // ── Pokémon mit dieser Kombination ──
            Card {
                visible: page.hasDef
                heading: "Pokémon mit " + page.defName()
                sub: page.examples.length === 0 ? "Keins in Platin (Originaldaten)"
                     : page.examples.length + (page.examples.length === 1 ? " Pokémon" : " Pokémon") + " in Platin (Originaldaten)"
                Flow {
                    Layout.fillWidth: true
                    visible: page.examples.length > 0
                    spacing: 6
                    Repeater {
                        model: page.examples
                        Label {
                            required property var modelData
                            text: modelData.name
                            font.pixelSize: 13
                            color: Theme.text
                            leftPadding: 9; rightPadding: 9; topPadding: 4; bottomPadding: 4
                            background: Rectangle { radius: 12; color: Theme.windowHover }
                        }
                    }
                }
            }

            Label {
                Layout.fillWidth: true
                Layout.topMargin: Theme.pad
                visible: !page.hasAtk && !page.hasDef
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                text: "Wähle oben einen Angriffstyp, einen Verteidiger – oder beides."
                font.pixelSize: 14
                color: Theme.muted
            }
        }
    }

    // ── Bausteine ──

    // Auswahlfeld (Angriff / Verteidiger / 2. Typ)
    component Slot: AbstractButton {
        id: slot
        required property string role
        property int typeId: -1
        property string placeholder
        readonly property bool isActive: page.active === role

        Layout.fillWidth: true
        Layout.preferredWidth: 1
        implicitHeight: 74
        focusPolicy: Qt.NoFocus
        onClicked: page.active = role

        background: Rectangle {
            radius: 12
            color: slot.hovered && !slot.isActive ? Theme.windowHover : Theme.window
            border.width: slot.isActive ? 2 : 1
            border.color: slot.isActive ? Theme.accent : Theme.line
        }
        contentItem: ColumnLayout {
            spacing: 6
            Label {
                Layout.alignment: Qt.AlignHCenter
                text: page.roleName(slot.role)
                font.pixelSize: 11
                font.weight: Font.DemiBold
                font.capitalization: Font.AllUppercase
                font.letterSpacing: 0.6
                color: slot.isActive ? Theme.accent : Theme.muted
            }
            Item {
                Layout.fillWidth: true
                Layout.preferredHeight: 28
                TypeChip {
                    anchors.fill: parent
                    visible: slot.typeId >= 0
                    small: true
                    removable: true
                    typeId: slot.typeId
                    text: page.typeName(slot.typeId)
                    onClicked: page.clearSlot(slot.role)
                }
                Label {
                    anchors.centerIn: parent
                    visible: slot.typeId < 0
                    text: slot.placeholder
                    font.pixelSize: 13
                    color: Theme.muted
                    opacity: 0.8
                }
            }
        }
    }

    // Karte mit Überschrift
    component Card: Rectangle {
        id: card
        default property alias content: inner.data
        property string heading
        property string sub

        Layout.fillWidth: true
        implicitHeight: inner.implicitHeight + 2 * Theme.pad
        radius: Theme.radius
        color: Theme.window
        border.color: Theme.line
        border.width: 1

        ColumnLayout {
            id: inner
            x: Theme.pad
            y: Theme.pad
            width: parent.width - 2 * Theme.pad
            spacing: 10
            Label {
                Layout.fillWidth: true
                visible: card.heading !== ""
                text: card.heading
                font.pixelSize: 16
                font.weight: Font.DemiBold
                color: Theme.text
                wrapMode: Text.WordWrap
            }
            Label {
                Layout.fillWidth: true
                Layout.topMargin: -8
                visible: card.sub !== ""
                text: card.sub
                font.pixelSize: 12
                color: Theme.muted
            }
        }
    }

    // Eine Wirkungsstufe: „×2 Schwach“ und die betroffenen Typen
    component GroupRow: RowLayout {
        id: group
        property real mult: 1
        property string label
        property var list: []

        Layout.fillWidth: true
        visible: list.length > 0
        spacing: 12

        Label {
            Layout.preferredWidth: 38
            Layout.alignment: Qt.AlignTop
            Layout.topMargin: 2
            text: page.multText(group.mult)
            font.pixelSize: 17
            font.weight: Font.Bold
            color: page.multColor(group.mult)
        }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 6
            Label {
                text: group.label
                font.pixelSize: 12
                color: Theme.muted
            }
            Flow {
                Layout.fillWidth: true
                spacing: 6
                Repeater {
                    model: group.list
                    TypeChip {
                        required property var modelData
                        small: true
                        enabled: false   // nur Anzeige
                        typeId: modelData
                        text: page.typeName(modelData)
                    }
                }
            }
        }
    }
}
