pragma Singleton
import QtQuick
import QtCore

QtObject {
  property Settings preferences: Settings {
    id: appearance
    category: "Appearance"
    property bool dark: false
  }
  property alias dark: appearance.dark
  readonly property color paper: dark ? "#20211f" : "#f6f3eb"
  readonly property color ink: dark ? "#eeeae1" : "#21221e"
  readonly property color muted: dark ? "#b9b7ae" : "#66655c"
  readonly property color rule: dark ? "#343633" : "#dedbd1"
  readonly property string serif: "Bitstream Charter"
  readonly property string mono: "Liberation Mono"
  readonly property int small: 12
  readonly property int title: 22
  readonly property int unit: 8
  readonly property int gap: 3 * unit

  function columnWidth(windowWidth: real): int {
    return Math.round(Math.max(640, Math.min(800, windowWidth * 0.6)))
  }
}
