pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts

Controls.Dialog {
  id: dialog
  required property EntryModel pages
  property int row: -1
  anchors.centerIn: parent
  width: Math.min(370, parent.width - Theme.gap)
  modal: true
  title: "Edit date"
  standardButtons: Controls.Dialog.Save | Controls.Dialog.Cancel

  function show(index: int) {
    EditorCommands.commitInput()
    row = index
    field.text = pages.pageDate(index)
    picker.month = new Date(field.text + "T12:00:00")
    open()
    field.forceActiveFocus()
    field.selectAll()
  }

  onAccepted: pages.setPageDate(row, field.text)

  contentItem: ColumnLayout {
    spacing: Theme.unit
    Controls.TextField {
      id: field
      Layout.fillWidth: true
      placeholderText: "YYYY-MM-DD"
      Accessible.name: "Journal date, year-month-day"
      font.family: Theme.mono
      onTextEdited: {
        const date = new Date(text + "T12:00:00")
        if (Qt.formatDate(date, "yyyy-MM-dd") === text)
          picker.month = date
      }
      onAccepted: dialog.accept()
    }
    MonthPicker {
      id: picker
      Layout.fillWidth: true
      compact: dialog.parent.height < 470
      day: field.text
      onChosen: (key) => field.text = key
    }
  }
}
