// PokéHub Emu – Farben und Maße aller Seiten (angelehnt an das Hub-Theme „Klassik“, theme.css)
// Gleiche Werte später in Jetpack Compose übernehmen, damit Windows-Vorschau und Android gleich aussehen.
pragma Singleton
import QtQuick

QtObject {
    // Flächen (dunkles Navy wie die Hub-Handyseite)
    readonly property color bg: "#0d0f2b"          // Hintergrund
    readonly property color window: "#161838"      // Menüfenster / Karten
    readonly property color windowHover: "#1e2150"
    readonly property color line: Qt.rgba(1, 1, 1, 0.09)

    // Schrift
    readonly property color text: "#e0e8f9"
    readonly property color muted: "#8899cc"

    // Akzente: Cyan für Bedienelemente, Gelb nur für kleine Hervorhebungen (nie für Knöpfe)
    readonly property color accent: "#57d2ff"
    readonly property color highlight: "#ffda08"

    // Maße (logische Pixel ≈ dp auf Android)
    readonly property int pad: 16
    readonly property int gap: 12
    readonly property int radius: 16
    readonly property int rowHeight: 68
}
