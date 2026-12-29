pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts

ColumnLayout {
  id: picker
  property date month: new Date()
  property string day
  property var days: null
  property bool compact: false
  signal shifted()
  signal chosen(string key)
  spacing: Theme.unit

  function shift(delta: int) {
    month = new Date(month.getFullYear(), month.getMonth() + delta, 1)
    shifted()
  }

  RowLayout {
    FlatButton { text: "‹"; Accessible.name: "Previous month"; onClicked: picker.shift(-1) }
    Text {
      Layout.fillWidth: true
      color: Theme.ink
      horizontalAlignment: Text.AlignHCenter
      font.family: Theme.serif
      font.pixelSize: 20
      text: Qt.formatDate(picker.month, "MMMM yyyy")
    }
    FlatButton {
      text: "Today"
      onClicked: {
        picker.month = new Date()
        picker.chosen(Qt.formatDate(picker.month, "yyyy-MM-dd"))
      }
    }
    FlatButton { text: "›"; Accessible.name: "Next month"; onClicked: picker.shift(1) }
  }
  GridLayout {
    id: grid
    Layout.fillWidth: true
    columns: 7
    columnSpacing: 0
    rowSpacing: 0
    readonly property int year: picker.month.getFullYear()
    readonly property int month: picker.month.getMonth()
    readonly property int offset: (new Date(year, month, 1).getDay() + 6) % 7
    Repeater {
      model: ["Mo", "Tu", "We", "Th", "Fr", "Sa", "Su"]
      Text {
        required property string modelData
        Layout.fillWidth: true
        Layout.preferredWidth: 1
        text: modelData
        color: Theme.muted
        font.family: Theme.mono
        font.pixelSize: Theme.small
        horizontalAlignment: Text.AlignHCenter
      }
    }
    Repeater {
      model: 42
      FlatButton {
        id: cell
        required property int index
        readonly property date date: new Date(grid.year, grid.month, index - grid.offset + 1)
        readonly property string key: Qt.formatDate(date, "yyyy-MM-dd")
        Layout.fillWidth: true
        Layout.preferredWidth: 1
        Layout.preferredHeight: picker.compact ? 22 : 31
        text: date.getMonth() === grid.month ? date.getDate().toString() : ""
        Accessible.name: key
        enabled: !!text && (!picker.days || picker.days.has(key))
        opacity: enabled ? 1 : 0.35
        checked: key === picker.day
        onClicked: picker.chosen(key)
        Rectangle {
          anchors.bottom: parent.bottom
          anchors.horizontalCenter: parent.horizontalCenter
          width: 12
          height: 2
          color: Theme.ink
          visible: !!picker.days && cell.enabled
        }
      }
    }
  }
}
