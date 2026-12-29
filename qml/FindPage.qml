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
    picker.month = selected ? new Date(selected.day + "T12:00:00") : new Date()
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

  onClosed: entries = []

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
      FlatButton {
        text: "Calendar"
        checked: finder.calendar
        onClicked: finder.calendar = !finder.calendar
      }
      FlatButton { text: "×"; Accessible.name: "Close"; onClicked: finder.close() }
    }
    MonthPicker {
      id: picker
      Layout.fillWidth: true
      visible: finder.calendar
      compact: finder.height < 460
      days: finder.days
      day: finder.day
      onShifted: finder.day = ""
      onChosen: (key) => finder.day = key === finder.day ? "" : key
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
      FlatButton { visible: !!finder.day; text: "All dates"; onClicked: finder.day = "" }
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
