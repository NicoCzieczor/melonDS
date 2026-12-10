// PokéHub Emu – Startseite: Gruppen wie im Hub („Nachschlagen“, „Rechner“), jede als Menüfenster wie im Spiel.
import QtQuick
import QtQuick.Controls.Material
import QtQuick.Layouts
import PokeHub

Page {
    id: page
    title: ""
    background: Rectangle { color: Theme.bg }

    // key = Name des Symbols/der Seite, step = Ausbaustufe (nur für die Platzhalter)
    signal openPage(string key, string title, string step)

    Flickable {
        anchors.fill: parent
        contentHeight: column.implicitHeight + 2 * Theme.pad
        boundsBehavior: Flickable.StopAtBounds
        ScrollIndicator.vertical: ScrollIndicator { }

        ColumnLayout {
            id: column
            x: Theme.pad
            y: Theme.pad
            width: parent.width - 2 * Theme.pad
            spacing: Theme.gap

            // Kopf
            ColumnLayout {
                Layout.fillWidth: true
                Layout.bottomMargin: 4
                spacing: 2
                Label {
                    text: "Poké<font color='" + Theme.highlight + "'>Hub</font>"
                    textFormat: Text.StyledText
                    font.pixelSize: 30
                    font.weight: Font.Bold
                    color: Theme.text
                }
                Label {
                    text: Hub.gameName + " · " + Hub.dataLabel
                    font.pixelSize: 13
                    color: Theme.muted
                }
            }

            // Datenquelle: nur sichtbar, wenn das geladene Spiel lesbare Daten hat (z. B. randomisiertes Platin)
            Card {
                visible: Hub.romAvailable
                kicker: "Daten"
                Segmented {
                    Layout.alignment: Qt.AlignHCenter
                    options: [{ value: "original", text: "Original" }, { value: "rom", text: "Aus dem Spiel" }]
                    current: Hub.dataSource
                    onPicked: value => Hub.dataSource = value
                }
                Label {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    text: Hub.dataSource !== "rom"
                          ? "Werte, Attacken, Entwicklungen und Fundorte wie im normalen " + Hub.gameName + "."
                          : "Werte, Attacken, Entwicklungen und Fundorte aus der geladenen ROM. "
                            + (Hub.romSummary === "" ? "Sie sind identisch mit dem Original." : "Anders als im Original: " + Hub.romSummary + ".")
                    font.pixelSize: 12
                    color: Theme.muted
                }
            }

            // Anderes Spiel geladen, für das es noch keine eigenen Daten gibt → ehrlich sagen statt still Platin zu zeigen
            Rectangle {
                Layout.fillWidth: true
                visible: Hub.loadedGame.code !== undefined && !Hub.loadedGame.hasData
                implicitHeight: noteText.implicitHeight + 24
                radius: 12
                color: Theme.tint(Theme.window, "#ff9944", 0.16)
                border.color: Theme.tint(Theme.window, "#ff9944", 0.55)
                Label {
                    id: noteText
                    x: 14
                    y: 12
                    width: parent.width - 28
                    wrapMode: Text.WordWrap
                    text: "Geladen ist <b>" + (Hub.loadedGame.name || "") + "</b>. Dafür gibt es noch keine eigenen Daten – "
                          + "Pokédex und Fundorte zeigen " + Hub.gameName + "."
                    textFormat: Text.StyledText
                    font.pixelSize: 13
                    color: Theme.text
                }
            }

            SectionLabel { text: "Mein Spiel" }
            MenuWindow {
                Layout.fillWidth: true
                MenuRow {
                    iconSource: "qrc:/pokehub/icons/team.svg"
                    title: "Team"
                    description: Hub.live.state === "live" && Hub.live.party
                                 ? Hub.live.party.map(m => m.nick).join(", ")
                                 : "Team und Boxen live aus dem Spiel."
                    onClicked: page.openPage("team", title, "3c")
                }
                MenuRow {
                    readonly property var rp: Hub.runPage || ({})
                    readonly property var nextFight: rp.hasRun && rp.fights && rp.next < rp.fights.length ? rp.fights[rp.next] : null
                    iconSource: "qrc:/pokehub/icons/run.svg"
                    title: "Run"
                    description: nextFight ? "Als Nächstes: " + nextFight.kind + " " + nextFight.name
                                             + (rp.capLevel ? " · Level-Cap " + rp.capLevel : "")
                                           : "Kämpfe, Level-Cap und Friedhof."
                    onClicked: page.openPage("run", title, "5")
                }
                MenuRow {
                    iconSource: "qrc:/pokehub/icons/history.svg"
                    title: "Verlauf"
                    description: "Fänge, Tode und Entwicklungen dieses Runs."
                    onClicked: page.openPage("history", title, "4c")
                }
                MenuRow {
                    iconSource: "qrc:/pokehub/icons/routes.svg"
                    title: "Begegnungen"
                    description: "Erstbegegnung je Route und gesperrte Arten."
                    onClicked: page.openPage("routes", title, "8")
                }
            }

            SectionLabel { text: "Soul Link" }
            MenuWindow {
                Layout.fillWidth: true
                MenuRow {
                    // Ohne Session kurze Erklärung, sonst mit wem und ob er da ist
                    readonly property var duo: Hub.duo || ({})
                    readonly property var status: duo.status || ({})
                    iconSource: "qrc:/pokehub/icons/duo.svg"
                    title: "Duo"
                    description: !duo.mySlot ? "Mit deinem Partner verbinden – eure Teams live."
                               : !duo.partner ? "Code " + (status.code || "") + " · warte auf deinen Partner"
                               : "Mit " + (duo.partner.name || "Partner") + " · "
                                 + (status.state !== "online" ? "keine Verbindung" : status.partnerOnline ? "online" : "offline")
                    onClicked: page.openPage("duo", title, "7e")
                }
            }

            SectionLabel { text: "Nachschlagen" }
            MenuWindow {
                Layout.fillWidth: true
                MenuRow {
                    iconSource: "qrc:/pokehub/icons/pokedex.svg"
                    title: "Pokédex"
                    description: "Werte, Attacken, Fundorte und Entwicklungen."
                    onClicked: page.openPage("pokedex", title, "2d")
                }
            }

            SectionLabel { text: "Rechner" }
            MenuWindow {
                Layout.fillWidth: true
                MenuRow {
                    iconSource: "qrc:/pokehub/icons/types.svg"
                    title: "Typen"
                    description: "Typ-Effektivität für jede Kombination."
                    onClicked: page.openPage("types", title, "2c")
                }
                MenuRow {
                    iconSource: "qrc:/pokehub/icons/catch.svg"
                    title: "Fangrate"
                    description: "Fangchance für jeden Ball je nach Pokémon und Lage."
                    onClicked: page.openPage("catch", title, "2e")
                }
                MenuRow {
                    iconSource: "qrc:/pokehub/icons/damage.svg"
                    title: "Schaden"
                    description: "Schaden, KO-Chancen und Volltreffer berechnen."
                    onClicked: page.openPage("damage", title, "2f")
                }
            }

            Label {
                Layout.fillWidth: true
                Layout.topMargin: Theme.pad
                horizontalAlignment: Text.AlignHCenter
                text: "Strg+P oder Esc: zurück zum Spiel"
                font.pixelSize: 12
                color: Theme.muted
                opacity: 0.7
            }
        }
    }

    component SectionLabel: Label {
        Layout.topMargin: 6
        Layout.leftMargin: 4
        font.pixelSize: 13
        font.weight: Font.DemiBold
        font.capitalization: Font.AllUppercase
        font.letterSpacing: 0.8
        color: Theme.muted
    }
}
