pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls as Controls

Rectangle {
  id: sidebar
  required property var notebook
  required property EntryModel pages
  required property int current
  signal selected(int pageIndex)
  signal addPage()
  signal editDate(int pageIndex)
  signal renamePage()
  signal deletePage()
  signal exportNotebook()
  readonly property bool menuOpen: contextMenu.visible || bookMenu.visible

  Controls.Menu {
    id: bookMenu
    Controls.MenuItem {
      text: "Export notebook ZIP…"
      onTriggered: sidebar.exportNotebook()
    }
  }

  Controls.Menu {
    id: contextMenu
    property int targetRow
    function openTarget(): bool {
      return targetRow === sidebar.current || sidebar.pages.selectPage(targetRow)
    }
    Controls.MenuItem {
      text: "Rename"
      onTriggered: if (contextMenu.openTarget()) sidebar.renamePage()
    }
    Controls.MenuItem {
      text: "Duplicate"
      onTriggered: if (contextMenu.openTarget()) sidebar.pages.duplicateCurrent()
    }
    Controls.MenuItem {
      text: "Edit date…"
      onTriggered: sidebar.editDate(contextMenu.targetRow)
    }
    Controls.MenuSeparator {}
    Controls.MenuItem {
      text: "Delete…"
      onTriggered: if (contextMenu.openTarget()) sidebar.deletePage()
    }
  }
  color: Theme.rule

  component Link: Text {
    id: link
    signal clicked()
    height: 34
    verticalAlignment: Text.AlignVCenter
    textFormat: Text.PlainText
    font.family: Theme.mono
    font.pixelSize: 14
    color: Theme.ink
    font.underline: activeFocus || hover.hovered
    activeFocusOnTab: visible
    Accessible.role: Accessible.Button
    Accessible.name: text
    Accessible.onPressAction: clicked()
    Keys.onReturnPressed: clicked()
    Keys.onSpacePressed: clicked()
    HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
    TapHandler { onTapped: link.clicked() }
  }

  Row {
    id: notebookHeader
    x: Theme.unit * 2
    y: Theme.gap
    spacing: Theme.unit
    activeFocusOnTab: true
    TapHandler {
      acceptedButtons: Qt.RightButton
      onTapped: (point) => bookMenu.popup(notebookHeader, point.position.x, point.position.y)
    }
    Keys.onPressed: (event) => {
      if (event.key === Qt.Key_Menu || (event.key === Qt.Key_F10 && (event.modifiers & Qt.ShiftModifier))) {
        bookMenu.popup(notebookHeader, 0, notebookHeader.height)
        event.accepted = true
      }
    }
    NotebookIcon { tint: sidebar.notebook.tint ?? Theme.muted }
    Text {
      text: sidebar.notebook.name ?? ""
      width: sidebar.width - 72
      textFormat: Text.PlainText
      elide: Text.ElideRight
      font.family: Theme.serif
      font.pixelSize: Theme.title
      font.underline: notebookHeader.activeFocus
      color: Theme.ink
    }
  }

  ListView {
    id: pageList
    anchors.fill: parent
    anchors.margins: Theme.unit * 2
    anchors.topMargin: notebookHeader.y + notebookHeader.height + Theme.gap
    clip: true
    model: sidebar.pages
    // Inserting a row can shift ListView's index even when the model stays at 0.
    Connections {
      target: sidebar.pages
      function onStateChanged() { pageList.currentIndex = sidebar.pages.current }
    }
    boundsBehavior: Flickable.StopAtBounds
    delegate: Link {
      id: row
      required property int index
      required property string title
      required property string date
      width: ListView.view.width
      height: Theme.gap * 1.75
      leftPadding: Theme.unit
      rightPadding: stamp.width + Theme.unit
      text: title.trim() || "Untitled"
      elide: Text.ElideRight
      font.family: Theme.serif
      font.pixelSize: 17
      font.bold: ListView.isCurrentItem
      onClicked: sidebar.selected(index)
      TapHandler {
        acceptedButtons: Qt.RightButton
        onTapped: (point) => {
          contextMenu.targetRow = row.index
          contextMenu.popup(row, point.position.x, point.position.y)
        }
      }
      Keys.onPressed: (event) => {
        if (event.key === Qt.Key_Menu || (event.key === Qt.Key_F10 && (event.modifiers & Qt.ShiftModifier) !== 0)) {
          contextMenu.targetRow = row.index
          contextMenu.popup(row, 0, row.height)
          event.accepted = true
        }
      }
      Rectangle {
        visible: row.ListView.isCurrentItem
        width: 3
        height: 18
        anchors.verticalCenter: parent.verticalCenter
        color: sidebar.notebook.tint ?? Theme.ink
      }
      Text {
        id: stamp
        x: Math.min(row.implicitWidth - width,
                    row.width - width)
        anchors.verticalCenter: parent.verticalCenter
        text: "[" + row.date + "]"
        font.family: Theme.mono
        font.pixelSize: Theme.small
        color: Theme.muted
      }
    }
    footer: Link {
      width: ListView.view.width
      leftPadding: Theme.unit
      text: "+ New page"
      onClicked: sidebar.addPage()
    }
  }
}
