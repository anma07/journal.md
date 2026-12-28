pragma Singleton
import QtQuick

QtObject {
  readonly property color paper: "#f6f3eb"
  readonly property color ink: "#21221e"
  readonly property color muted: "#66655c"
  readonly property color rule: "#dedbd1"
  readonly property string serif: "Bitstream Charter"
  readonly property string mono: "Liberation Mono"
  readonly property int small: 12
  readonly property int title: 22
  readonly property int unit: 8
  readonly property int gap: 3 * unit
}
