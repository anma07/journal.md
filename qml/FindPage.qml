pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts

Controls.Dialog {
  id: finder
  required property EntryModel pages
  property var entries: []
  property string day: ""
  property bool calendar: false
  property date month: new Date()
  readonly property var days: new Set(entries.map(item => item.day))
  readonly property string needle: query.text.trim().toLowerCase()
  readonly property var matches: entries.filter(item =>
    (!day || item.day === day) && (!needle || item.title.toLowerCase().includes(needle)
      || item.body.toLowerCase().includes(needle)))
  modal: true
  anchors.centerIn: parent
  width: Math.min(540, parent.width - Theme.gap)
  height: Math.min(calendar ? 630 : 440, parent.height - Theme.gap)
  padding: Theme.unit * 2
  background: Rectangle { color: Theme.paper; border.color: Theme.rule }

  function show(byDate: bool) {
    query.clear()
    day = ""
    calendar = byDate
    entries = pages.searchEntries()
    const selected = entries.find(item => item.row === pages.current)
    month = selected ? new Date(selected.day + "T12:00:00") : new Date()
    open()
    query.forceActiveFocus()
  }

  function choose(index: int) {
    const entry = matches[index]
    if (!entry)
      return
    close()
    if (entry.row !== pages.current)
      pages.selectPage(entry.row)
  }

  function shift(delta: int) {
    day = ""
    month = new Date(month.getFullYear(), month.getMonth() + delta, 1)
  }

  onClosed: entries = []

  component Button: Controls.AbstractButton {
    id: button
    implicitWidth: Math.max(30, label.implicitWidth + 12)
    implicitHeight: 32
    background: Rectangle {
      color: button.hovered || button.visualFocus || button.checked ? Theme.rule : "transparent"
    }
    contentItem: Text {
      id: label
      text: button.text
      color: Theme.ink
      font.family: Theme.mono
      font.pixelSize: 13
      horizontalAlignment: Text.AlignHCenter
      verticalAlignment: Text.AlignVCenter
    }
  }

  contentItem: ColumnLayout {
    spacing: Theme.unit
    RowLayout {
      Controls.TextField {
        id: query
        Layout.fillWidth: true
        placeholderText: "Search titles and text"
        color: Theme.ink
        placeholderTextColor: Theme.muted
        background: Rectangle {
          color: Theme.paper
          border.color: query.activeFocus ? Theme.muted : Theme.rule
        }
        Accessible.name: placeholderText
        onAccepted: finder.choose(results.currentIndex)
        Keys.onDownPressed: results.incrementCurrentIndex()
        Keys.onUpPressed: results.decrementCurrentIndex()
      }
      Button {
        text: "Calendar"
        checked: finder.calendar
        onClicked: finder.calendar = !finder.calendar
      }
      Button { text: "×"; Accessible.name: "Close"; onClicked: finder.close() }
    }
    RowLayout {
      visible: finder.calendar
      Button { text: "‹"; Accessible.name: "Previous month"; onClicked: finder.shift(-1) }
      Text {
        Layout.fillWidth: true
        color: Theme.ink
        horizontalAlignment: Text.AlignHCenter
        font.family: Theme.serif
        font.pixelSize: 20
        text: Qt.formatDate(finder.month, "MMMM yyyy")
      }
      Button {
        text: "Today"
        onClicked: {
          finder.month = new Date()
          finder.day = Qt.formatDate(finder.month, "yyyy-MM-dd")
        }
      }
      Button { text: "›"; Accessible.name: "Next month"; onClicked: finder.shift(1) }
    }
    GridLayout {
      id: grid
      visible: finder.calendar
      Layout.fillWidth: true
      columns: 7
      columnSpacing: 0
      rowSpacing: 0
      readonly property int year: finder.month.getFullYear()
      readonly property int month: finder.month.getMonth()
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
        Button {
          id: cell
          required property int index
          readonly property date date: new Date(grid.year, grid.month, index - grid.offset + 1)
          readonly property string key: Qt.formatDate(date, "yyyy-MM-dd")
          Layout.fillWidth: true
          Layout.preferredWidth: 1
          Layout.preferredHeight: finder.height < 460 ? 22 : 31
          text: date.getMonth() === grid.month ? date.getDate().toString() : ""
          Accessible.name: key
          enabled: !!text && finder.days.has(key)
          opacity: enabled ? 1 : 0.35
          checked: key === finder.day
          onClicked: finder.day = checked ? "" : key
          Rectangle {
            anchors.bottom: parent.bottom
            anchors.horizontalCenter: parent.horizontalCenter
            width: 12
            height: 2
            color: Theme.ink
            visible: cell.enabled
          }
        }
      }
    }
    RowLayout {
      Text {
        Layout.fillWidth: true
        text: finder.matches.length + (finder.matches.length === 1 ? " page" : " pages")
              + (finder.day ? " · " + finder.day : "")
        color: Theme.muted
        font.family: Theme.mono
        font.pixelSize: Theme.small
      }
      Button { visible: !!finder.day; text: "All dates"; onClicked: finder.day = "" }
    }
    ListView {
      id: results
      Layout.fillWidth: true
      Layout.fillHeight: true
      clip: true
      model: finder.matches
      onModelChanged: currentIndex = finder.matches.length ? 0 : -1
      Keys.onReturnPressed: finder.choose(currentIndex)
      delegate: Controls.AbstractButton {
        id: row
        required property var modelData
        required property int index
        width: results.width
        height: 56
        text: modelData.title || "Untitled"
        onClicked: finder.choose(index)
        background: Rectangle {
          color: row.hovered || row.visualFocus || row.ListView.isCurrentItem ? Theme.rule : "transparent"
        }
        contentItem: Column {
          spacing: 2
          Text {
            width: parent.width
            text: row.text
            textFormat: Text.PlainText
            elide: Text.ElideRight
            font.family: Theme.serif
            font.pixelSize: 18
            color: Theme.ink
          }
          Text {
            width: parent.width
            readonly property int start: Math.max(0, row.modelData.body.toLowerCase().indexOf(finder.needle) - 18)
            text: row.modelData.day + "  " + (row.modelData.error ||
                  row.modelData.body.slice(start, start + 100).replace(/\s+/g, " "))
            textFormat: Text.PlainText
            elide: Text.ElideRight
            font.pixelSize: Theme.small
            color: Theme.muted
          }
        }
      }
    }
  }
}
