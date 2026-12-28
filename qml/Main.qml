pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Dialogs

Window {
  id: root
  width: 900
  height: 740
  minimumWidth: 380
  minimumHeight: 400
  visible: true
  title: Qt.application.name
  color: Theme.paper

  property var opened: null
  // The editor prototype keeps drafts separate even for copies with the same UUID.
  readonly property var sessions: ({})

  JournalController {
    id: journal
    onOpened: (location, id, name, tint) => {
      const key = location.toString() + "|" + id
      if (!root.sessions[key])
        root.sessions[key] = { current: 0, pages: [] }
      root.opened = { name, tint, session: root.sessions[key] }
    }
    onSettingsFailed: root.report("Notebook opened, but the recent list could not be saved.")
  }

  function report(message: string) {
    if (message) {
      failure.text = message
      failure.open()
    }
  }

  MessageDialog { id: failure; title: "Notebook error" }
  FolderDialog {
    id: openFolder
    title: "Open a folder containing notebook.json"
    onAccepted: root.report(journal.openNotebook(selectedFolder))
  }
  FolderDialog {
    id: parentFolder
    title: "Choose where to create a new notebook folder"
    onAccepted: details.show(selectedFolder, "", "#c45c43")
  }

  Controls.Dialog {
    id: details
    property url location
    property bool creating
    property color tint
    anchors.centerIn: parent
    width: Math.min(400, root.width - Theme.gap)
    modal: true
    title: creating ? "New notebook" : "Edit notebook"

    function show(folder: url, name: string, color: color) {
      creating = !name
      location = folder
      field.text = name
      tint = color
      problem.text = ""
      open()
      field.forceActiveFocus()
      field.selectAll()
    }

    function submit() {
      const error = creating
        ? journal.createNotebook(location, field.text, tint)
        : journal.editNotebook(location, field.text, tint)
      if (error)
        problem.text = error
      else
        close()
    }

    contentItem: Column {
      spacing: Theme.unit * 2
      Controls.TextField {
        id: field
        width: parent.width
        placeholderText: "Notebook name"
        Accessible.name: placeholderText
        onAccepted: details.submit()
      }
      Controls.Label {
        width: parent.width
        elide: Text.ElideMiddle
        textFormat: Text.PlainText
        text: (details.creating ? "Create in " : "Folder stays at ") + details.location
      }
      Row {
        spacing: Theme.unit
        Repeater {
          model: ["#c45c43", "#688468", "#536fa3", "#d29a37", "#a96578", "#545158", "#47878b"]
          Controls.AbstractButton {
            id: swatch
            required property string modelData
            width: 32
            height: 38
            Accessible.name: "Colour " + modelData
            Accessible.checked: Qt.colorEqual(details.tint, modelData)
            onClicked: details.tint = modelData
            background: Rectangle {
              color: "transparent"
              border.width: swatch.visualFocus || Qt.colorEqual(details.tint, swatch.modelData) ? 2 : 0
              border.color: swatch.palette.text
              NotebookIcon { anchors.centerIn: parent; tint: swatch.modelData }
            }
          }
        }
      }
      Controls.Label {
        id: problem
        width: parent.width
        textFormat: Text.PlainText
        wrapMode: Text.Wrap
        visible: text.length > 0
      }
      Row {
        spacing: Theme.unit
        Controls.Button {
          text: details.creating ? "Create" : "Save"
          enabled: field.text.trim().length > 0
          onClicked: details.submit()
        }
        Controls.Button { text: "Cancel"; onClicked: details.close() }
      }
    }
  }

  Loader {
    anchors.fill: parent
    active: root.opened !== null
    focus: active
    sourceComponent: WritingPage {
      notebook: root.opened ?? {}
      Component.onCompleted: loadNotebook(notebook.session)
      onBack: {
        root.opened = null
        library.forceActiveFocus(Qt.TabFocusReason)
      }
    }
  }

  component Link: Controls.AbstractButton {
    id: link
    implicitWidth: caption.implicitWidth + Theme.unit
    implicitHeight: 40
    contentItem: Text {
      id: caption
      text: link.text
      font.family: Theme.mono
      font.pixelSize: 14
      color: Theme.ink
      font.underline: link.visualFocus || link.hovered
      verticalAlignment: Text.AlignVCenter
      horizontalAlignment: Text.AlignHCenter
    }
  }

  Column {
    id: page
    visible: !root.opened
    anchors.horizontalCenter: parent.horizontalCenter
    width: Math.min(640, root.width - 2 * Theme.gap)
    y: Theme.gap * 2
    spacing: Theme.gap

    Item {
      width: parent.width
      height: 40
      Text {
        anchors.verticalCenter: parent.verticalCenter
        text: root.title
        color: Theme.muted
        font.family: Theme.mono
        font.pixelSize: 16
      }
      Row {
        anchors.right: parent.right
        spacing: Theme.unit
        Link { text: "Open…"; onClicked: openFolder.open() }
        Link { text: "+ New"; onClicked: parentFolder.open() }
      }
    }
    Text {
      text: "Notebooks"
      color: Theme.ink
      font.family: Theme.serif
      font.pixelSize: 42
      font.letterSpacing: -1
    }
    Text {
      visible: library.count === 0
      text: "Create a notebook or open an existing notebook folder."
      width: parent.width
      wrapMode: Text.Wrap
      font.family: Theme.serif
      font.pixelSize: 19
      color: Theme.muted
    }
    ListView {
      id: library
      width: page.width
      height: Math.max(0, root.height - page.y - y - Theme.gap)
      clip: true
      focus: true
      boundsBehavior: Flickable.StopAtBounds
      model: journal.notebooks
      delegate: Item {
        id: entry
        required property url location
        required property string name
        required property color tint
        required property bool available
        width: ListView.view.width
        height: Theme.unit * 9
        function openBook() { root.report(journal.openNotebook(location)) }
        Keys.onReturnPressed: openBook()
        Keys.onEnterPressed: openBook()
        Rectangle { width: parent.width; height: 1; color: Theme.rule }
        Controls.AbstractButton {
          id: openButton
          anchors.left: parent.left
          anchors.right: edit.left
          height: parent.height
          Accessible.name: "Open " + entry.name
          onClicked: entry.openBook()
          NotebookIcon {
            id: icon
            anchors.verticalCenter: parent.verticalCenter
            tint: entry.tint
          }
          Column {
            anchors.verticalCenter: parent.verticalCenter
            x: icon.width + Theme.unit * 2
            width: parent.width - x - Theme.unit
            spacing: 3
            Text {
              width: parent.width
              textFormat: Text.PlainText
              text: entry.name
              elide: Text.ElideRight
              font.family: Theme.serif
              font.pixelSize: Theme.title
              color: Theme.ink
              font.underline: openButton.hovered || openButton.visualFocus
                              || (library.activeFocus && entry.ListView.isCurrentItem)
            }
            Text {
              width: parent.width
              textFormat: Text.PlainText
              text: (entry.available ? "" : "Unavailable · ") + entry.location
              elide: Text.ElideMiddle
              font.family: Theme.mono
              font.pixelSize: Theme.small
              color: Theme.muted
            }
          }
        }
        Link {
          id: edit
          anchors.right: parent.right
          anchors.verticalCenter: parent.verticalCenter
          visible: entry.available
          text: "Edit"
          onClicked: details.show(entry.location, entry.name, entry.tint)
        }
      }
    }
  }
}
