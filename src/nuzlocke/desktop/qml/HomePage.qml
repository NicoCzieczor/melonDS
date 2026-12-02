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
                    text: Hub.gameName + " · Originaldaten"
                    font.pixelSize: 13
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
