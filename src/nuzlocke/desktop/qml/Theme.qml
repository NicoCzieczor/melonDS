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

    // Multiplikator-Farben wie im Hub (Typrechner/style.css .m4 … .m0)
    function multColor(m) {
        return m >= 4 ? "#ff5555" : m >= 2 ? "#ff9944" : m >= 1 ? "#a9abc2" : m >= 0.5 ? "#40c8cc" : m > 0 ? "#68b0f5" : "#8a8aa0"
    }

    // Typ-Symbole: Grafik der Hub-Webseite (WebP mit Transparenz, trotz .png). Wird einmal geladen und neben der .exe
    // zwischengespeichert (PokeHubNet) – liegt bewusst nicht im Repo.
    readonly property url typeSheet: "https://nicoczieczor.github.io/Pokemon-Hub/Typrechner/Types.png"
    // Lage je Typ in der Grafik (5 × 4 Felder à 216 × 239 px): [Spalte, Zeile, Mitte x, Mitte y] – aus Hub Typrechner/app.js
    readonly property var typeIcons: [
        [4, 0, 104.5, 110],   // Normal
        [0, 1, 114, 108],     // Kampf
        [1, 2, 105, 102],     // Flug
        [3, 2, 113, 103],     // Gift
        [0, 3, 108, 96.5],    // Boden
        [1, 3, 104, 94],      // Gestein
        [0, 2, 111, 102.5],   // Käfer
        [2, 2, 114, 101.5],   // Geist
        [2, 1, 113.5, 108],   // Stahl
        [1, 0, 103.5, 111],   // Feuer
        [2, 0, 115, 110.5],   // Wasser
        [0, 0, 115, 109],     // Pflanze
        [3, 0, 112, 111],     // Elektro
        [4, 2, 105, 105],     // Psycho
        [3, 3, 116, 95.5],    // Eis
        [3, 1, 112, 108],     // Drache
        [1, 1, 106, 107],     // Unlicht
        [4, 3, 104, 96]       // ??? (Mitte geschätzt)
    ]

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
