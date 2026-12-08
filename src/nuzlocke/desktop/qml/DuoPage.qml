// PokéHub Emu – Duo (Soul Link mit dem Partner, Phase 7e; Vorlage Android DuoPage.kt). Ohne Session: erstellen oder
// per Code beitreten. In der Session oben eine schmale Code-Zeile und die Reiter Team | Box | Friedhof | Offen
// (Nico, 08.12.2026) – beide bleiben stehen, nur der Inhalt scrollt, jeder Reiter behält seine Stelle.
// Daten: Hub.duo = views::duoPage, Hub.duoLinks = views::duoLinks (Felder in core/hub_views.h). Die Verbindung läuft im
// Hintergrund ab Programmstart (PokeHubDuo), auch wenn dieses Fenster zu ist.
import QtQuick
import QtQuick.Controls.Material
import QtQuick.Layouts
import PokeHub

Page {
    id: page
    title: "Duo"
    background: Rectangle { color: Theme.bg }

    readonly property var duo: Hub.duo || ({})
    readonly property var status: duo.status || ({})
    readonly property int mySlot: duo.mySlot || 0
    readonly property var links: Hub.duoLinks
    readonly property bool hasLinks: links !== undefined && links !== null
    readonly property string partnerName: duo.partner && duo.partner.name ? duo.partner.name : "Partner"
    readonly property string error: status.error || ""
    readonly property string busy: status.busy || ""

    property string view: "team"            // team | box | grave | open
    property bool confirmLeave: false
    property bool codeTouched: false        // Feld einmal mit dem letzten Code vorbelegt

    // Nach dem Verlassen (oder Neustart ohne Session): Feld mit dem letzten Code vorbelegen – ein Klick, und man ist wieder drin
    readonly property string lastCode: status.lastCode || ""
    function prefill() {
        if (mySlot === 0 && !codeTouched && codeInput.text === "" && lastCode !== "") {
            codeInput.text = lastCode
            codeTouched = true
        }
    }
    onLastCodeChanged: prefill()
    onMySlotChanged: prefill()
    Component.onCompleted: prefill()

    function join() {
        if (codeInput.text.length === 6 && page.busy === "")
            Hub.duoJoin(codeInput.text)
    }
    function errorText(e) {
        return e === "not_found" ? "Diesen Code gibt es nicht (vertippt oder abgelaufen)."
             : e === "full" ? "Die Session ist schon voll – zwei Spieler sind drin."
             : e === "too_many" ? "Zu viele Fehlversuche. Versuch es in einer Stunde nochmal."
             : e === "website" ? "Das ist eine Session der Website. Die App braucht eine eigene – erstelle eine neue."
             : e === "lost" ? "Du bist nicht mehr in der Session (Platz übernommen oder Session gelöscht)."
             : e === "offline" ? "Keine Verbindung zum Server. Bist du online?"
             : "Das hat nicht geklappt. Versuch es nochmal."
    }
    function openPokedex(m) {
        page.StackView.view.push(Qt.resolvedUrl("PokemonPage.qml"),
                                 { speciesId: m.species, form: m.form ?? -1, female: m.female === true })
    }

    // ── Ohne Session: erstellen oder beitreten ──
    Flickable {
        visible: page.mySlot === 0
        anchors.fill: parent
        contentHeight: noSession.implicitHeight + 2 * Theme.pad
        boundsBehavior: Flickable.StopAtBounds
        ScrollIndicator.vertical: ScrollIndicator { }

        ColumnLayout {
            id: noSession
            x: Theme.pad
            y: Theme.pad
            width: parent.width - 2 * Theme.pad
            spacing: Theme.gap

            ErrorBox { visible: page.error !== "" }

            Rectangle {
                Layout.alignment: Qt.AlignHCenter
                Layout.topMargin: 8
                implicitWidth: 72
                implicitHeight: 72
                radius: 36
                color: Theme.tint(Theme.bg, Theme.accent, 0.14)
                Image {
                    anchors.centerIn: parent
                    source: "qrc:/pokehub/icons/duo.svg"
                    sourceSize: Qt.size(36, 36)
                }
            }
            Label {
                Layout.fillWidth: true
                Layout.bottomMargin: 4
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                text: "Verbinde dich mit deinem Soul-Link-Partner. Ihr seht dann gegenseitig eure Teams – live, auch die KP im Kampf."
                font.pixelSize: 14
                color: Theme.muted
            }

            Card {
                kicker: "Neue Session"
                sub: "Du bekommst einen Code, den du deinem Partner schickst."
                BigButton {
                    text: page.busy === "create" ? "Erstelle …" : "Session erstellen"
                    enabled: page.busy === ""
                    onClicked: Hub.duoCreate()
                }
            }

            Card {
                kicker: "Beitreten"
                sub: "Code von deinem Partner eingeben."
                // 6 Zeichen 0–9/A–Z; groß nur in der Anzeige (der Kern nimmt beides)
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: 56
                    radius: 12
                    color: Theme.surface
                    border.width: codeInput.activeFocus ? 2 : 1
                    border.color: codeInput.activeFocus ? Theme.accent : Theme.line
                    TextInput {
                        id: codeInput
                        anchors.fill: parent
                        anchors.leftMargin: 12
                        anchors.rightMargin: 12
                        horizontalAlignment: TextInput.AlignHCenter
                        verticalAlignment: TextInput.AlignVCenter
                        maximumLength: 6
                        validator: RegularExpressionValidator { regularExpression: /[A-Za-z0-9]{0,6}/ }
                        font.pixelSize: 26
                        font.family: "Consolas"      // Null mit Strich – Codes enthalten O und 0
                        font.weight: Font.Bold
                        font.letterSpacing: 6
                        font.capitalization: Font.AllUppercase
                        color: Theme.text
                        selectionColor: Theme.accent
                        selectedTextColor: Theme.accentText
                        onTextEdited: page.codeTouched = true
                        onAccepted: page.join()
                    }
                    Label {
                        visible: codeInput.text === ""
                        anchors.centerIn: parent
                        text: "ABC123"
                        font: codeInput.font
                        color: Theme.tint(Theme.surface, Qt.color(Theme.muted), 0.45)
                    }
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.IBeamCursor
                        onPressed: mouse => { codeInput.forceActiveFocus(); mouse.accepted = false }
                    }
                }
                BigButton {
                    text: page.busy === "join" ? "Trete bei …" : "Beitreten"
                    enabled: codeInput.text.length === 6 && page.busy === ""
                    onClicked: page.join()
                }
            }
        }
    }

    // ── In der Session ──
    ColumnLayout {
        visible: page.mySlot !== 0
        anchors.fill: parent
        spacing: 0

        // Klebt oben: Code-Zeile + Reiter
        ColumnLayout {
            Layout.fillWidth: true
            Layout.leftMargin: Theme.pad
            Layout.rightMargin: Theme.pad
            Layout.topMargin: 12
            Layout.bottomMargin: 10
            spacing: 10

            ErrorBox { visible: page.error !== "" }
            SessionBar { }
            ConfirmBox {
                visible: page.confirmLeave
                title: "Session verlassen?"
                text: "Dein Partner bleibt drin – mit dem Code " + (page.status.code || "") + " kommst du jederzeit wieder rein."
                okText: "Verlassen"
                onCancel: page.confirmLeave = false
                onOk: {
                    page.confirmLeave = false
                    codeInput.text = page.status.code || ""
                    page.codeTouched = true
                    Hub.duoLeave()
                }
            }
            DuoTabs { }
        }
        Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.line }

        // Jeder Reiter ein eigener Flickable → behält seine Scroll-Stelle
        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: ["team", "box", "grave", "open"].indexOf(page.view)

            TabScroll {
                ColumnLayout {
                    width: parent.width
                    spacing: Theme.gap
                    // Partner zuerst (sein Team ist das Neue), dann das eigene
                    Hint {
                        visible: !page.duo.partner
                        text: "Schick deinem Partner den Code (oben, antippen kopiert). Sobald er beitritt, erscheint hier sein Team."
                    }
                    TeamBlock {
                        visible: !!page.duo.partner
                        side: page.duo.partner || ({})
                        title: page.partnerName
                        live: page.status.partnerOnline === true
                        battle: !!page.duo.partner && page.duo.partner.battle === true
                    }
                    Label {
                        visible: !page.duo.me
                        text: "Du"
                        font.pixelSize: 16
                        font.weight: Font.Bold
                        color: Theme.text
                    }
                    Hint {
                        visible: !page.duo.me
                        text: "Lade deinen Spielstand im Spiel („Weiter“) – dein Team wird dann automatisch geteilt."
                    }
                    TeamBlock {
                        visible: !!page.duo.me
                        side: page.duo.me || ({})
                        title: (page.duo.me && page.duo.me.name ? page.duo.me.name : "Du") + " (du)"
                        live: page.status.state === "online"
                        battle: Hub.live.inBattle === true
                    }
                }
            }
            TabScroll {
                ColumnLayout {
                    width: parent.width
                    Hint { text: page.waitText() || "Box kommt im nächsten Schritt (7e2)." }
                }
            }
            TabScroll {
                ColumnLayout {
                    width: parent.width
                    Hint { text: page.waitText() || "Friedhof kommt im nächsten Schritt (7e2)." }
                }
            }
            TabScroll {
                ColumnLayout {
                    width: parent.width
                    Hint { text: page.waitText() || "Offen kommt im nächsten Schritt (7e2)." }
                }
            }
        }
    }

    // Paare gibt es erst, wenn beide Seiten da sind
    function waitText() {
        if (page.hasLinks)
            return ""
        return !page.duo.partner ? "Sobald dein Partner beigetreten ist, siehst du hier eure Paare."
                                 : "Lade deinen Spielstand im Spiel („Weiter“) – dann erscheinen eure Paare."
    }

    // ── Bausteine ──

    // Inhalt eines Reiters: scrollt, Ränder wie die anderen Seiten
    component TabScroll: Flickable {
        id: scroll
        default property alias content: holder.data
        clip: true
        contentHeight: holder.childrenRect.height + 2 * Theme.pad
        boundsBehavior: Flickable.StopAtBounds
        ScrollIndicator.vertical: ScrollIndicator { }
        Item {
            id: holder
            x: Theme.pad
            y: Theme.pad
            width: scroll.width - 2 * Theme.pad
        }
    }

    // Schmale Code-Zeile: Code (antippen = kopieren), wer online ist, ⋯ = Kopieren / Verlassen
    component SessionBar: Rectangle {
        id: bar
        readonly property string code: page.status.code || ""
        readonly property bool online: page.status.state === "online"
        Layout.fillWidth: true
        implicitHeight: 48
        radius: 14
        border.width: 1
        border.color: Theme.line
        gradient: Gradient {
            GradientStop { position: 0; color: Theme.cardTop }
            GradientStop { position: 1; color: Theme.cardBottom }
        }
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 8
            anchors.rightMargin: 2
            spacing: 10
            AbstractButton {
                id: codeButton
                implicitWidth: codeLabel.implicitWidth + 8
                implicitHeight: 36
                hoverEnabled: true
                onClicked: { Hub.copyText(bar.code); copied.restart() }
                ToolTip.text: "Code kopieren"
                ToolTip.visible: hovered
                ToolTip.delay: 600
                background: Rectangle {
                    radius: 8
                    color: codeButton.hovered ? Theme.surfaceHover : "transparent"
                }
                contentItem: Label {
                    id: codeLabel
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    text: bar.code
                    font.pixelSize: 19
                    font.family: "Consolas"
                    font.weight: Font.Bold
                    font.letterSpacing: 2
                    color: Theme.accent
                }
            }
            Label {
                visible: copied.running
                text: "kopiert"
                font.pixelSize: 12
                color: Theme.muted
                Timer { id: copied; interval: 1500 }
            }
            Item { Layout.fillWidth: true }
            Presence { visible: bar.online; text: "Du"; on: true }
            Presence {
                // Ohne eigene Verbindung wissen wir nicht, ob der Partner da ist
                text: !bar.online ? "Keine Verbindung …" : !page.duo.partner ? "Kein Partner" : page.partnerName
                on: bar.online && page.status.partnerOnline === true
            }
            ToolButton {
                id: moreButton
                text: "⋯"
                font.pixelSize: 20
                font.weight: Font.Bold
                Material.foreground: Theme.muted
                onClicked: barMenu.popup(moreButton, 0, moreButton.height)
                Menu {
                    id: barMenu
                    Material.background: Theme.window
                    MenuItem { text: "Code kopieren"; onTriggered: Hub.copyText(bar.code) }
                    MenuItem { text: "Session verlassen (Spieler " + page.mySlot + ")"; onTriggered: page.confirmLeave = true }
                }
            }
        }
    }

    component Presence: RowLayout {
        id: presence
        property string text
        property bool on: false
        spacing: 6
        Rectangle { implicitWidth: 8; implicitHeight: 8; radius: 4; color: presence.on ? "#50e880" : Theme.muted }
        Label { text: presence.text; font.pixelSize: 13; color: presence.on ? Theme.text : Theme.muted }
    }

    // Reiter wie der schlichte Umschalter; „Offen“ mit Zahl, solange etwas zu klären ist
    component DuoTabs: Rectangle {
        id: tabs
        readonly property int todo: page.hasLinks ? (page.links.todo || 0) : 0
        Layout.fillWidth: true
        implicitHeight: 42
        radius: 21
        color: Theme.surface
        border.width: 1
        border.color: Theme.line
        RowLayout {
            anchors.fill: parent
            anchors.margins: 4
            spacing: 0
            Repeater {
                model: [{ key: "team", text: "Team" }, { key: "box", text: "Box" },
                        { key: "grave", text: "Friedhof" }, { key: "open", text: "Offen" }]
                delegate: AbstractButton {
                    id: tab
                    required property var modelData
                    readonly property bool on: page.view === modelData.key
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.preferredWidth: 1
                    hoverEnabled: true
                    onClicked: page.view = modelData.key
                    background: Rectangle {
                        radius: height / 2
                        color: tab.on ? Theme.accent : tab.hovered ? Theme.surfaceHover : Theme.surface
                    }
                    contentItem: Item {
                        RowLayout {
                            anchors.centerIn: parent
                            spacing: 5
                            Label {
                                text: tab.modelData.text
                                font.pixelSize: 13
                                font.weight: Font.Bold
                                color: tab.on ? Theme.accentText : Theme.muted
                            }
                            Rectangle {
                                visible: tab.modelData.key === "open" && tabs.todo > 0
                                implicitWidth: Math.max(18, todoText.implicitWidth + 8)
                                implicitHeight: 18
                                radius: 9
                                color: Theme.warning
                                Label {
                                    id: todoText
                                    anchors.centerIn: parent
                                    text: tabs.todo
                                    font.pixelSize: 11
                                    font.weight: Font.Black
                                    color: Theme.accentText
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    // Ein Team (6 Kacheln wie auf der Team-Seite) mit Name, Orden und Live/Kampf/Letzter Stand
    component TeamBlock: ColumnLayout {
        id: block
        property var side: ({})
        property string title
        property bool live: false
        property bool battle: false
        Layout.fillWidth: true
        spacing: 10
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 0
                Label {
                    Layout.fillWidth: true
                    text: block.title
                    font.pixelSize: 16
                    font.weight: Font.Bold
                    color: Theme.text
                    wrapMode: Text.WordWrap
                }
                Label {
                    Layout.fillWidth: true
                    text: (block.side.champion ? "Champ" : (block.side.badges || 0) + " Orden")
                          + " · " + (block.side.playTime || "") + " h"
                          + (block.side.dead > 0 ? " · " + block.side.dead + " tot" : "")
                    font.pixelSize: 12
                    color: Theme.muted
                }
            }
            LiveChip { lost: !block.live; inBattle: block.live && block.battle }
        }
        Hint {
            visible: !block.side.team || block.side.team.length === 0
            text: "Noch keine Pokémon im Team."
        }
        GridLayout {
            Layout.fillWidth: true
            Layout.topMargin: 6      // Platz für die Schildchen auf dem oberen Rand
            columns: 2
            columnSpacing: 10
            rowSpacing: 14
            Repeater {
                model: block.side.team || []
                delegate: MonTile {
                    required property var modelData
                    mon: modelData
                    death: modelData.dead ? ({ level: modelData.deathLevel }) : undefined
                    mark: page.hasLinks && page.links.marks ? page.links.marks[modelData.key] : undefined
                    partners: page.hasLinks && page.links.partners ? (page.links.partners[modelData.key] || []) : []
                    // Paar-Schublade kommt in 7e2 – bis dahin der Pokédex
                    onClicked: page.openPokedex(modelData)
                }
            }
        }
    }

    component Hint: Label {
        Layout.fillWidth: true
        Layout.topMargin: 4
        Layout.bottomMargin: 4
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.WordWrap
        font.pixelSize: 13
        color: Theme.muted
    }

    // Großer Knopf in Akzentfarbe (Erstellen, Beitreten); gesperrt grau
    component BigButton: AbstractButton {
        id: big
        Layout.fillWidth: true
        implicitHeight: 48
        hoverEnabled: true
        background: Rectangle {
            radius: 12
            color: !big.enabled ? Theme.surface : big.down ? Theme.tint(Theme.accent, "#000000", 0.15)
                 : big.hovered ? Theme.tint(Theme.accent, "#ffffff", 0.12) : Theme.accent
        }
        contentItem: Label {
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            text: big.text
            font.pixelSize: 15
            font.weight: Font.Bold
            color: big.enabled ? Theme.accentText : Theme.muted
        }
    }

    component ErrorBox: Rectangle {
        Layout.fillWidth: true
        implicitHeight: errorRow.implicitHeight + 8
        radius: 12
        color: Theme.tint(Theme.window, "#ff8f9f", 0.14)
        border.width: 1
        border.color: Theme.tint(Theme.window, "#ff8f9f", 0.55)
        RowLayout {
            id: errorRow
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            anchors.leftMargin: 14
            anchors.rightMargin: 2
            Label {
                Layout.fillWidth: true
                text: page.errorText(page.error)
                wrapMode: Text.WordWrap
                font.pixelSize: 13
                color: Theme.text
            }
            ToolButton {
                text: "✕"
                font.pixelSize: 14
                Material.foreground: Theme.muted
                onClicked: Hub.duoClearError()
            }
        }
    }

    // Rückfrage im Inhalt (kein eigenes Fenster): Titel, Text, Abbrechen / OK
    component ConfirmBox: Rectangle {
        id: confirm
        property string title
        property string text
        property string okText: "OK"
        property bool danger: true
        signal ok()
        signal cancel()
        Layout.fillWidth: true
        implicitHeight: confirmColumn.implicitHeight + 24
        radius: 12
        color: Theme.tint(Theme.window, confirm.danger ? Theme.deadRed : Theme.accent, 0.16)
        border.width: 1
        border.color: Theme.tint(Theme.window, confirm.danger ? Theme.deadRed : Theme.accent, 0.6)
        ColumnLayout {
            id: confirmColumn
            x: 14; y: 12
            width: parent.width - 28
            spacing: 6
            Label {
                Layout.fillWidth: true
                text: confirm.title
                font.pixelSize: 15
                font.weight: Font.Bold
                color: Theme.text
                wrapMode: Text.WordWrap
            }
            Label {
                Layout.fillWidth: true
                text: confirm.text
                font.pixelSize: 13
                color: Theme.muted
                wrapMode: Text.WordWrap
            }
            RowLayout {
                Layout.alignment: Qt.AlignRight
                spacing: 8
                Button { text: "Abbrechen"; flat: true; onClicked: confirm.cancel() }
                Button {
                    text: confirm.okText
                    highlighted: true
                    Material.accent: confirm.danger ? Theme.deadRed : Theme.accent
                    onClicked: confirm.ok()
                }
            }
        }
    }
}
