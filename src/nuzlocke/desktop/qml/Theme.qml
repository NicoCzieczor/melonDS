// PokéHub Emu – Farben und Maße aller Seiten (angelehnt an das Hub-Theme „Klassik“, theme.css)
// Gleiche Werte später in Jetpack Compose übernehmen, damit Windows-Vorschau und Android gleich aussehen.
pragma Singleton
import QtQuick

QtObject {
    // Flächen (dunkles Navy wie die Hub-Handyseite)
    readonly property color bg: "#0d0f2b"          // Hintergrund
    readonly property color window: "#161838"      // Menüfenster / Karten
    readonly property color windowHover: "#1e2150"
    readonly property color line: "#2b2e5e"                // Ränder (deckend)
    // Deckende Flächen auf Karten (Nico: nichts halbtransparent, alles ganz gefüllt)
    readonly property color surface: "#20234f"             // Kacheln, Knöpfe, Felder
    readonly property color surfaceHover: "#2a2e63"
    readonly property color cardTop: "#262952"             // Karten-Verlauf wie Hub .card, aber deckend
    readonly property color cardBottom: "#191b42"
    readonly property color accentText: "#0b1530"            // Schrift auf Akzentfläche
    // Deckende Mischung: Farbe c mit Anteil a über einer deckenden Grundfarbe base
    function tint(base, c, a) { return Qt.tint(base, Qt.rgba(c.r, c.g, c.b, a)) }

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

    // Pokémon-Sprites aus Platin (PokeAPI, wie im Hub online geladen und zwischengespeichert). Formen haben eigene
    // PokeAPI-Nummern (z. B. 10007 = Giratina-Urform).
    function spriteUrl(id) {
        return id > 0 ? "https://raw.githubusercontent.com/PokeAPI/sprites/master/sprites/pokemon/versions/generation-iv/platinum/" + id + ".png" : ""
    }
    // Wertebalken wie im Hub (PokemonInfo statBarColor)
    function statColor(v) { return v < 50 ? "#F87171" : v < 80 ? "#FBBF24" : v < 100 ? "#A3E635" : "#34D399" }
    // Attacken-Klasse wie im Hub (.move-cat-*): [Hintergrund, Schrift, Text]
    function moveCat(cat) {
        // Hintergrund deckend gemischt (wie Hub, aber ohne Durchsicht)
        return cat === "phys" ? [tint(window, "#c03028", 0.35), "#f87171", "Phys."]
             : cat === "spec" ? [tint(window, "#6050a0", 0.45), "#a78bfa", "Spez."]
             : [tint(window, "#488488", 0.40), "#6dd8d8", "Status"]
    }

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
