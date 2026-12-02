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

    // Wirkung: über 1 warm, unter 1 kühl, 0 grau – gleich in Angriff und Verteidigung
    readonly property color strong: "#ff9a6b"
    readonly property color weak: "#8fb3ff"

    // Typfarben wie im Hub (TYPE_HEX in SaveViewer/main.js), Reihenfolge 0 Normal … 16 Unlicht, 17 ???
    readonly property var typeColors: ['#bbbbaa', '#bb5544', '#96caff', '#9553cd', '#a67439', '#bbaa66', '#92c12a',
        '#6e4370', '#aaaabb', '#ff421c', '#2c9be3', '#62bc5a', '#ffdc00', '#ff6380', '#74cfc0', '#5670be', '#4e4545', '#68a090']
    function typeColor(t) { return t >= 0 && t < typeColors.length ? typeColors[t] : "#888888" }
    // Schrift auf einer farbigen Fläche: dunkel auf hellen Farben (Elektro, Eis …), sonst weiß
    function onColor(c) {
        const col = Qt.color(c)
        return 0.299 * col.r + 0.587 * col.g + 0.114 * col.b > 0.6 ? "#111827" : "#ffffff"
    }

    // Maße (logische Pixel ≈ dp auf Android)
    readonly property int pad: 16
    readonly property int gap: 12
    readonly property int radius: 16
    readonly property int rowHeight: 68
}
