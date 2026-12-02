// PokéHub Emu – Pokédex-Detailseite (Vorlage: Hub PokemonInfo/). Platin-Originaldaten aus nuzlocke-core (Hub.speciesDetail).
// Reihenfolge wie im Hub: Steckbrief, Basiswerte, Typ-Wirkung, Fähigkeiten, Entwicklung, Attacken, Fundorte, Details.
import QtQuick
import QtQuick.Controls.Material
import QtQuick.Layouts
import QtQuick.Shapes
import PokeHub

Page {
    id: page
    property int speciesId: 1
    property int form: -1
    property string moveTab: "level"

    readonly property var info: Hub.speciesDetail(speciesId, form)
    title: info.name || ""
    background: Rectangle { color: Theme.bg }

    function openSpecies(id) {
        if (id !== speciesId)
            page.StackView.view.push(Qt.resolvedUrl("PokemonPage.qml"), { speciesId: id })
    }
    function typeName(t) { return Hub.types[t] ? Hub.types[t].de : "" }

    Flickable {
        id: flick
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

            // ── Steckbrief ──
            Card {
                // Sprite groß und mittig auf einem weichen Schein in der Farbe des ersten Typs – ohne harte Kante, damit er
                // zu jeder Sprite-Größe passt (feste Kreise/Plattformen passten nicht: DS-Sprites sitzen unterschiedlich im Bild)
                Item {
                    id: hero
                    Layout.alignment: Qt.AlignHCenter
                    implicitWidth: 200
                    implicitHeight: 166
                    readonly property color tc: Theme.typeColor((page.info.types || [0])[0])
                    Shape {
                        anchors.fill: parent
                        preferredRendererType: Shape.CurveRenderer
                        ShapePath {
                            strokeColor: "transparent"
                            fillGradient: RadialGradient {
                                centerX: 100; centerY: 86; centerRadius: 100
                                focalX: 100; focalY: 86
                                GradientStop { position: 0; color: Qt.rgba(hero.tc.r, hero.tc.g, hero.tc.b, 0.30) }
                                GradientStop { position: 0.55; color: Qt.rgba(hero.tc.r, hero.tc.g, hero.tc.b, 0.10) }
                                GradientStop { position: 1; color: Qt.rgba(hero.tc.r, hero.tc.g, hero.tc.b, 0) }
                            }
                            PathAngleArc { centerX: 100; centerY: 86; radiusX: 100; radiusY: 86; startAngle: 0; sweepAngle: 360 }
                        }
                    }
                    Image {
                        anchors.horizontalCenter: parent.horizontalCenter
                        y: -4
                        width: 160
                        height: 160
                        source: Theme.spriteUrl(page.info.sprite)
                        asynchronous: true
                        smooth: false        // Pixelgrafik scharf auf das Doppelte vergrößern
                        fillMode: Image.PreserveAspectFit
                    }
                }
                Label {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: 2
                    text: page.info.name || ""
                    font.pixelSize: 26
                    font.weight: Font.Black
                    color: Theme.text
                }
                Label {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: -8
                    text: "#" + String(page.speciesId).padStart(3, "0") + (page.info.category ? "  ·  " + page.info.category : "")
                    font.pixelSize: 13
                    color: Theme.muted
                }
                Row {
                    Layout.alignment: Qt.AlignHCenter
                    spacing: 6
                    Repeater {
                        model: page.info.types || []
                        TypeChip {
                            required property var modelData
                            enabled: false
                            typeId: modelData
                            text: page.typeName(modelData)
                        }
                    }
                }

                // Formen (Giratina, Rotom, Deoxys …)
                Flow {
                    Layout.fillWidth: true
                    visible: (page.info.forms || []).length > 0
                    spacing: 6
                    Repeater {
                        model: page.info.forms || []
                        Pill {
                            required property var modelData
                            text: modelData.name
                            checked: modelData.index === page.form
                            onClicked: page.form = modelData.index
                        }
                    }
                }

                // Kurzinfos
                GridLayout {
                    Layout.fillWidth: true
                    columns: 3
                    columnSpacing: 8
                    rowSpacing: 8
                    Fact { label: "Größe"; value: page.info.height || "" }
                    Fact { label: "Gewicht"; value: page.info.weight || "" }
                    Fact { label: "Fangrate"; value: String(page.info.catchRate ?? "") }
                    Fact { Layout.columnSpan: 3; label: "Geschlecht"; value: page.info.gender || "" }
                }
            }

            // ── Basiswerte ──
            Card {
                kicker: "Basiswerte"
                Repeater {
                    model: page.info.stats || []
                    RowLayout {
                        required property var modelData
                        Layout.fillWidth: true
                        spacing: 10
                        Label {
                            Layout.preferredWidth: 92
                            horizontalAlignment: Text.AlignRight
                            text: modelData.label
                            font.pixelSize: 12
                            font.weight: Font.Bold
                            color: Theme.muted
                        }
                        Rectangle {
                            Layout.fillWidth: true
                            height: 8
                            radius: 4
                            color: Qt.rgba(1, 1, 1, 0.08)
                            Rectangle {
                                width: parent.width * Math.min(1, modelData.value / 255)
                                height: parent.height
                                radius: 4
                                color: Theme.statColor(modelData.value)
                                Behavior on width { NumberAnimation { duration: 400; easing.type: Easing.OutCubic } }
                            }
                        }
                        Label {
                            Layout.preferredWidth: 32
                            horizontalAlignment: Text.AlignRight
                            text: modelData.value
                            font.pixelSize: 13
                            font.weight: Font.Black
                            color: Theme.text
                        }
                    }
                }
                Rectangle { Layout.fillWidth: true; height: 1; color: Theme.line }
                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        Layout.fillWidth: true
                        text: "Gesamt"
                        font.pixelSize: 11
                        font.weight: Font.Bold
                        font.capitalization: Font.AllUppercase
                        font.letterSpacing: 0.8
                        color: Theme.muted
                    }
                    Label {
                        text: page.info.total ?? ""
                        font.pixelSize: 18
                        font.weight: Font.Black
                        color: Theme.accent
                    }
                }
            }

            // ── Typ-Wirkung ──
            Card {
                kicker: "Typ-Wirkung"
                sub: "Wie Attacken jedes Typs auf " + (page.info.name || "") + " wirken"
                EffectRow { mult: 4; label: "Doppelt schwach"; list: page.info.defense ? page.info.defense.x4 : [] }
                EffectRow { mult: 2; label: "Schwach"; list: page.info.defense ? page.info.defense.x2 : [] }
                EffectRow { mult: 0.5; label: "Resistent"; list: page.info.defense ? page.info.defense.x05 : [] }
                EffectRow { mult: 0.25; label: "Doppelt resistent"; list: page.info.defense ? page.info.defense.x025 : [] }
                EffectRow { mult: 0; label: "Immun"; list: page.info.defense ? page.info.defense.x0 : [] }
            }

            // ── Fähigkeiten ──
            Card {
                kicker: "Fähigkeiten"
                Repeater {
                    model: page.info.abilities || []
                    Rectangle {
                        required property var modelData
                        Layout.fillWidth: true
                        implicitHeight: abilityCol.implicitHeight + 24
                        radius: 12
                        color: Qt.rgba(1, 1, 1, 0.04)
                        border.color: Theme.line
                        ColumnLayout {
                            id: abilityCol
                            x: 14
                            y: 12
                            width: parent.width - 28
                            spacing: 4
                            Label {
                                text: modelData.name
                                font.pixelSize: 15
                                font.weight: Font.Black
                                color: Theme.text
                            }
                            Label {
                                Layout.fillWidth: true
                                text: modelData.desc
                                wrapMode: Text.WordWrap
                                font.pixelSize: 13
                                lineHeight: 1.25
                                color: Theme.muted
                            }
                        }
                    }
                }
            }

            // ── Entwicklung ── gemeinsame Anfangsstufen einmal, darunter eingerückt die Zweige (z. B. Evoli)
            Card {
                id: evoCard
                kicker: "Entwicklung"
                readonly property var paths: page.info.evolutions || []
                readonly property bool none: paths.length === 1 && paths[0].length === 1
                readonly property int shared: {
                    if (paths.length <= 1)
                        return paths.length ? paths[0].length : 0
                    let k = 0
                    while (paths.every(p => p.length > k && p[k].id === paths[0][k].id))
                        k++
                    return k
                }
                Label {
                    Layout.fillWidth: true
                    visible: evoCard.none
                    text: "Entwickelt sich nicht."
                    font.pixelSize: 13
                    font.italic: true
                    color: Theme.muted
                }
                EvoRow {
                    visible: !evoCard.none
                    steps: evoCard.paths.length ? evoCard.paths[0].slice(0, evoCard.shared) : []
                }
                Repeater {
                    model: evoCard.paths.length > 1 ? evoCard.paths : []
                    EvoRow {
                        required property var modelData
                        Layout.leftMargin: 28
                        arrowWidth: 112
                        steps: modelData.slice(evoCard.shared)
                    }
                }
            }

            // ── Attacken ──
            Card {
                id: movesCard
                kicker: "Attacken"
                readonly property var moves: page.info.moves || ({})
                readonly property var current: moves[page.moveTab] || []

                Flow {
                    Layout.fillWidth: true
                    spacing: 6
                    Repeater {
                        model: [["level", "Level"], ["tm", "TM/VM"], ["tutor", "Tutor"], ["egg", "Ei"]]
                        Pill {
                            required property var modelData
                            text: modelData[1] + "  " + (movesCard.moves[modelData[0]] || []).length
                            checked: page.moveTab === modelData[0]
                            onClicked: page.moveTab = modelData[0]
                        }
                    }
                }
                Label {
                    visible: movesCard.current.length === 0
                    text: "Keine."
                    font.pixelSize: 13
                    font.italic: true
                    color: Theme.muted
                }
                Repeater {
                    model: movesCard.current
                    MoveRow {
                        required property var modelData
                        move: modelData
                    }
                }
            }

            // ── Fundorte ──
            Card {
                kicker: "Fundorte in " + Hub.gameName
                sub: (page.info.encounters || []).length === 0
                     ? "Nicht wild anzutreffen – z. B. Starter, Geschenk, Entwicklung, Ei oder besondere Begegnung."
                     : "Wilde Pokémon (Originaldaten)"
                Repeater {
                    model: page.info.encounters || []
                    ColumnLayout {
                        required property var modelData
                        Layout.fillWidth: true
                        spacing: 4
                        Label {
                            text: modelData.location + (modelData.area ? " · " + modelData.area : "")
                            font.pixelSize: 14
                            font.weight: Font.Bold
                            color: Theme.text
                        }
                        Repeater {
                            model: modelData.rows
                            RowLayout {
                                required property var modelData
                                Layout.fillWidth: true
                                spacing: 8
                                Label {
                                    Layout.preferredWidth: 78
                                    Layout.alignment: Qt.AlignTop
                                    text: modelData.label
                                    font.pixelSize: 12
                                    font.weight: Font.Bold
                                    color: Theme.accent
                                }
                                Label {
                                    Layout.fillWidth: true
                                    text: modelData.detail
                                    wrapMode: Text.WordWrap
                                    font.pixelSize: 12
                                    color: Theme.muted
                                }
                                Label {
                                    Layout.alignment: Qt.AlignTop
                                    text: modelData.levels
                                    font.pixelSize: 12
                                    font.weight: Font.Bold
                                    color: Theme.text
                                }
                            }
                        }
                    }
                }
            }

            // ── Details ──
            Card {
                kicker: "Details"
                GridLayout {
                    Layout.fillWidth: true
                    columns: 2
                    columnSpacing: 12
                    rowSpacing: 8
                    DetailRow { label: "Wachstum"; value: page.info.growth || "" }
                    DetailRow { label: "Ei-Gruppen"; value: page.info.eggGroups || "" }
                    DetailRow { label: "Schlüpfen"; value: page.info.hatch || "" }
                    DetailRow { label: "Basis-EP"; value: String(page.info.baseExp ?? "") }
                    DetailRow { label: "EV-Ertrag"; value: page.info.evYield || "" }
                    DetailRow { label: "Freundschaft"; value: String(page.info.friendship ?? "") }
                    DetailRow { label: "Trägt (wild)"; value: page.info.heldItems || "—" }
                }
            }
        }
    }

    // ── Bausteine ──

    // Umschalter-Knopf (Formen, Attacken-Reiter)
    component Pill: AbstractButton {
        id: pill
        checkable: true
        focusPolicy: Qt.NoFocus
        hoverEnabled: true
        implicitHeight: 32
        leftPadding: 14
        rightPadding: 14
        background: Rectangle {
            radius: 16
            color: pill.checked ? Qt.rgba(Theme.accent.r, Theme.accent.g, Theme.accent.b, 0.18)
                                : pill.hovered ? Qt.rgba(1, 1, 1, 0.06) : Qt.rgba(1, 1, 1, 0.03)
            border.width: 1
            border.color: pill.checked ? Theme.accent : Theme.line
        }
        contentItem: Label {
            text: pill.text
            font.pixelSize: 13
            font.weight: Font.Bold
            color: pill.checked ? Theme.accent : Theme.muted
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
    }

    // Kurzinfo-Kachel (Größe, Gewicht …)
    component Fact: Rectangle {
        property string label
        property string value
        Layout.fillWidth: true
        Layout.preferredWidth: 1
        implicitHeight: 52
        radius: 12
        color: Qt.rgba(1, 1, 1, 0.04)
        border.color: Theme.line
        Column {
            anchors.centerIn: parent
            spacing: 2
            Label {
                anchors.horizontalCenter: parent.horizontalCenter
                text: parent.parent.label
                font.pixelSize: 10
                font.weight: Font.Bold
                font.capitalization: Font.AllUppercase
                font.letterSpacing: 0.6
                color: Theme.muted
            }
            Label {
                anchors.horizontalCenter: parent.horizontalCenter
                text: parent.parent.value
                font.pixelSize: 14
                font.weight: Font.Black
                color: Theme.text
            }
        }
    }

    // Zeile im Details-Raster
    component DetailRow: RowLayout {
        property string label
        property string value
        Layout.columnSpan: 2
        Layout.fillWidth: true
        spacing: 12
        Label {
            Layout.preferredWidth: 96
            Layout.alignment: Qt.AlignTop
            text: parent.label
            font.pixelSize: 12
            font.weight: Font.Bold
            color: Theme.muted
        }
        Label {
            Layout.fillWidth: true
            text: parent.value
            wrapMode: Text.WordWrap
            font.pixelSize: 13
            color: Theme.text
        }
    }

    // Eine Attacke: Level/TM, Name, Werte, Typ, Klasse
    component MoveRow: RowLayout {
        id: mrow
        property var move: ({})
        readonly property var cat: Theme.moveCat(move.cat)
        Layout.fillWidth: true
        spacing: 10
        Label {
            Layout.preferredWidth: 40
            text: mrow.move.tag || ""
            font.pixelSize: 12
            font.weight: Font.Black
            color: Theme.accent
        }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 1
            Label {
                Layout.fillWidth: true
                text: mrow.move.name || ""
                font.pixelSize: 14
                font.weight: Font.Bold
                color: Theme.text
                elide: Text.ElideRight
            }
            Label {
                Layout.fillWidth: true
                text: "Stärke " + mrow.move.power + " · Gen. " + mrow.move.acc + " · AP " + mrow.move.pp
                font.pixelSize: 11
                color: Theme.muted
                elide: Text.ElideRight
            }
        }
        TypeIcon {
            typeId: mrow.move.type ?? -1
            size: 22
        }
        Label {
            Layout.preferredWidth: 46
            horizontalAlignment: Text.AlignHCenter
            text: mrow.cat[2]
            font.pixelSize: 10
            font.weight: Font.Black
            font.capitalization: Font.AllUppercase
            color: mrow.cat[1]
            topPadding: 3; bottomPadding: 3
            background: Rectangle { radius: 6; color: mrow.cat[0] }
        }
    }

    // Eine Reihe Entwicklungsstufen; vor jeder Stufe mit Bedingung ein Pfeil samt Bedingung
    component EvoRow: Flow {
        id: evoRow
        property var steps: []
        property int arrowWidth: 0   // > 0: feste Breite (Zweige stehen bündig untereinander)
        Layout.fillWidth: true
        spacing: 4
        Repeater {
            model: evoRow.steps
            Row {
                required property var modelData
                spacing: 4
                Column {
                    visible: modelData.cond !== ""
                    anchors.verticalCenter: parent.verticalCenter
                    width: evoRow.arrowWidth > 0 ? evoRow.arrowWidth : Math.min(110, Math.max(44, condLabel.implicitWidth + 4))
                    Label {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: "→"
                        font.pixelSize: 16
                        color: Theme.muted
                    }
                    Label {
                        id: condLabel
                        width: parent.width
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.WordWrap
                        text: modelData.cond
                        font.pixelSize: 10
                        font.weight: Font.Bold
                        color: Theme.accent
                    }
                }
                AbstractButton {
                    id: stage
                    width: 76
                    height: 92
                    hoverEnabled: true
                    focusPolicy: Qt.NoFocus
                    onClicked: page.openSpecies(modelData.id)
                    background: Rectangle {
                        radius: 14
                        color: modelData.id === page.speciesId || stage.hovered ? Qt.rgba(1, 1, 1, 0.06) : "transparent"
                        border.width: 1
                        border.color: modelData.id === page.speciesId || stage.hovered ? Theme.accent : Theme.line
                    }
                    contentItem: Column {
                        spacing: 0
                        Image {
                            anchors.horizontalCenter: parent.horizontalCenter
                            width: 64
                            height: 64
                            source: Theme.spriteUrl(modelData.id)
                            asynchronous: true
                            smooth: true
                            mipmap: true
                            fillMode: Image.PreserveAspectFit
                        }
                        Label {
                            width: stage.width - 8
                            anchors.horizontalCenter: parent.horizontalCenter
                            horizontalAlignment: Text.AlignHCenter
                            text: modelData.name
                            font.pixelSize: 11
                            font.weight: Font.Bold
                            color: Theme.text
                            elide: Text.ElideRight
                        }
                    }
                }
            }
        }
    }
}
