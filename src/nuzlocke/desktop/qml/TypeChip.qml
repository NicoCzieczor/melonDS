// PokéHub Emu – Typ-Kärtchen wie im Hub (.chip): dezent in der Typfarbe getönt, mit Symbol.
// Ausgewählt: kräftiger getönt und heller Rand. Nicht antippbare Kärtchen (enabled: false) sind reine Anzeige.
import QtQuick
import QtQuick.Controls.Material
import QtQuick.Layouts

AbstractButton {
    id: chip
    property int typeId: -1
    property bool selected: false
    property bool small: false

    readonly property color tc: Theme.typeColor(typeId)

    implicitHeight: small ? 30 : 42
    implicitWidth: row.implicitWidth + leftPadding + rightPadding
    leftPadding: small ? 5 : 6
    rightPadding: small ? 10 : 12
    focusPolicy: Qt.NoFocus
    hoverEnabled: enabled

    scale: down ? 0.97 : 1
    Behavior on scale { NumberAnimation { duration: 90 } }

    background: Rectangle {
        radius: chip.small ? 9 : 12
        color: Qt.rgba(chip.tc.r, chip.tc.g, chip.tc.b, chip.selected ? 0.48 : chip.hovered ? 0.30 : 0.16)
        border.width: 1
        border.color: chip.selected ? Qt.rgba(1, 1, 1, 0.8)
                                    : Qt.rgba(chip.tc.r, chip.tc.g, chip.tc.b, chip.hovered ? 0.75 : 0.45)
        Behavior on color { ColorAnimation { duration: 120 } }
    }

    contentItem: RowLayout {
        id: row
        spacing: chip.small ? 6 : 8
        TypeIcon {
            typeId: chip.typeId
            size: chip.small ? 20 : 28
        }
        Label {
            Layout.fillWidth: true
            text: chip.text
            font.pixelSize: chip.small ? 12 : 13
            font.weight: Font.Bold
            color: Theme.text
            elide: Text.ElideRight
        }
    }
}
