// PokéHub Emu – farbiges Typ-Kärtchen („Feuer“). Antippbar; markiert, wenn ausgewählt.
import QtQuick
import QtQuick.Controls.Material

AbstractButton {
    id: chip
    property int typeId: -1
    property bool selected: false
    property bool small: false
    property bool removable: false   // zeigt ein ✕ (z. B. in den Auswahlfeldern)
    property string badge: ""        // kleine Markierung oben rechts, z. B. „A“ / „V“

    implicitHeight: small ? 28 : 38
    implicitWidth: label.implicitWidth + (small ? 18 : 24)
    focusPolicy: Qt.NoFocus

    background: Rectangle {
        radius: chip.small ? 7 : 9
        color: Theme.typeColor(chip.typeId)
        border.width: chip.selected ? 2 : 0
        border.color: Theme.text

        // Hell-Schimmer beim Drüberfahren/Drücken
        Rectangle {
            anchors.fill: parent
            radius: parent.radius
            color: "white"
            opacity: chip.down ? 0.22 : (chip.hovered ? 0.10 : 0)
        }

        Rectangle {
            visible: chip.badge !== ""
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.rightMargin: -5
            anchors.topMargin: -6
            width: Math.max(18, badgeText.implicitWidth + 8)
            height: 18
            radius: 9
            color: Theme.text
            Label {
                id: badgeText
                anchors.centerIn: parent
                text: chip.badge
                font.pixelSize: 10
                font.weight: Font.Bold
                color: Theme.bg
            }
        }
    }

    contentItem: Label {
        id: label
        text: chip.text + (chip.removable ? "  ✕" : "")
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        font.pixelSize: chip.small ? 12 : 13
        font.weight: Font.DemiBold
        color: Theme.onColor(Theme.typeColor(chip.typeId))
        elide: Text.ElideRight
    }
}
