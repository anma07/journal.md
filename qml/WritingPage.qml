pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Dialogs
import QtQuick.Controls as Controls

FocusScope {
  id: page
  required property var notebook
  property bool reading: false
  property bool sidebarOpen: !compact
  readonly property bool compact: width < 740
  property var session
  property int current: -1
  property string imageBase: ""
  signal back()

  ListModel { id: pageModel }

  function loadNotebook(data: var) {
    session = data
    if (!data.pages.length) {
      addPage("", "", "")
      return
    }
    pageModel.append(data.pages)
    selectPage(data.current)
  }

  function selectPage(index: int) {
    confirmation.stop()
    current = index
    session.current = index
    const draft = pageModel.get(index)
    imageBase = session.pages[index].base ?? ""
    heading.text = draft.title
    editor.text = draft.body
    editor.cursorPosition = 0
    scroll.contentY = 0
    if (compact && width > 0)
      sidebarOpen = false
    if (reading)
      preview.forceActiveFocus()
    else
      editor.forceActiveFocus()
  }

  function addPage(title: string, bodyText: string, base: string) {
    const draft = { title, body: bodyText, base, date: Qt.formatDate(new Date(), "dd MMM yyyy") }
    session.pages.unshift(draft)
    pageModel.insert(0, draft)
    reading = false
    selectPage(0)
    if (!title)
      heading.forceActiveFocus()
  }

  function format(marker: string) {
    const source = editor.text
    let start = editor.selectionStart
    const end = editor.selectionEnd
    let replacement
    let offset = 0
    if (marker.startsWith("#")) {
      start = source.slice(0, start).lastIndexOf("\n") + 1
      const line = source.slice(start, end)
      const prefix = line.match(/^#{1,6} /)?.[0] ?? ""
      replacement = (prefix === marker ? "" : marker) + line.slice(prefix.length)
    } else {
      const selected = source.slice(start, end)
      if (selected.length >= marker.length * 2 && selected.startsWith(marker)
          && selected.endsWith(marker)) {
        replacement = selected.slice(marker.length, -marker.length)
      } else {
        replacement = marker + selected + marker
        offset = marker.length
      }
    }
    EditorCommands.replace(editor.textDocument, start, end, replacement)
    editor.forceActiveFocus()
    editor.select(start + offset, start + replacement.length - offset)
    if (marker.startsWith("#"))
      editor.cursorPosition = start + replacement.length
  }

  function importFile(url: url) {
    const data = MarkdownFiles.read(url)
    if (data.error) {
      failure.text = data.error
      failure.open()
      return
    }
    addPage(data.title, data.body, data.base.toString())
  }

  function exportFile(url: url) {
    const error = MarkdownFiles.write(url, editor.text)
    if (error) {
      failure.text = error
      failure.open()
    } else {
      confirmation.restart()
    }
  }

  MessageDialog { id: failure; title: "Markdown file error" }
  FileDialog {
    id: importer
    title: "Import as a new page"
    nameFilters: ["Markdown (*.md *.markdown)"]
    onAccepted: page.importFile(selectedFile)
  }
  FileDialog {
    id: exporter
    title: "Export this page"
    fileMode: FileDialog.SaveFile
    defaultSuffix: "md"
    nameFilters: ["Markdown (*.md *.markdown)"]
    onAccepted: page.exportFile(selectedFile)
  }
  Timer { id: confirmation; interval: 2500 }

  function insertImage(url: url) {
    const path = url.toString().replace(/\(/g, "%28").replace(/\)/g, "%29").replace(/ /g, "%20")
    editor.insert(editor.cursorPosition, "\n\n![Image](" + path + ")\n\n")
    editor.forceActiveFocus()
  }

  FileDialog {
    id: picker
    title: "Insert image"
    nameFilters: ["Images (*.png *.jpg *.jpeg *.webp *.gif *.bmp)"]
    onAccepted: page.insertImage(selectedFile)
  }

  function toggleMode() {
    reading = !reading
    if (reading)
      preview.forceActiveFocus()
    else
      editor.forceActiveFocus()
  }

  Shortcut { sequence: "Ctrl+E"; onActivated: page.toggleMode() }
  Shortcut { sequence: "Escape"; onActivated: page.back() }

  Shortcut { sequence: "Ctrl+O"; onActivated: importer.open() }
  Shortcut { sequence: "Ctrl+S"; onActivated: exporter.open() }
  Shortcut { sequence: "Ctrl+B"; enabled: editor.activeFocus; onActivated: page.format("**") }
  Shortcut { sequence: "Ctrl+I"; enabled: editor.activeFocus; onActivated: page.format("*") }
  Shortcut { sequence: "Ctrl+1"; enabled: editor.activeFocus; onActivated: page.format("# ") }
  Shortcut { sequence: "Ctrl+2"; enabled: editor.activeFocus; onActivated: page.format("## ") }
  Shortcut { sequence: "Ctrl+3"; enabled: editor.activeFocus; onActivated: page.format("### ") }

  component Action: Text {
    id: action
    signal triggered()
    font.family: Theme.mono
    font.pixelSize: Theme.small + 1
    color: Theme.ink
    font.underline: activeFocus || pointer.hovered
    activeFocusOnTab: true
    verticalAlignment: Text.AlignVCenter
    height: Theme.gap * 2
    Accessible.role: Accessible.Button
    Accessible.name: text
    Accessible.onPressAction: triggered()
    Keys.onReturnPressed: triggered()
    Keys.onSpacePressed: triggered()
    HoverHandler { id: pointer; cursorShape: Qt.PointingHandCursor }
    TapHandler { onTapped: action.triggered() }
  }

  Action {
    id: library
    x: Theme.gap
    text: "← Notebooks"
    onTriggered: page.back()
  }
  Action {
    anchors.left: library.right
    anchors.leftMargin: Theme.gap
    text: page.sidebarOpen ? (page.compact ? "Close" : "Hide pages") : "Pages"
    onTriggered: page.sidebarOpen = !page.sidebarOpen
  }
  Action {
    id: commands
    anchors.right: mode.left
    anchors.rightMargin: Theme.gap
    visible: scroll.visible
    text: "Menu"
    onTriggered: menu.open()
    Controls.Menu {
      id: menu
      y: commands.height
      x: commands.width - width
      Controls.MenuItem { text: "Import Markdown…    Ctrl+O"; onTriggered: importer.open() }
      Controls.MenuItem { text: "Export Markdown…    Ctrl+S"; onTriggered: exporter.open() }
      Controls.MenuSeparator {}
      Controls.MenuItem { text: "Insert image…"; enabled: !page.reading; onTriggered: picker.open() }
      Controls.MenuItem { text: "Heading    Ctrl+1"; enabled: !page.reading; onTriggered: page.format("# ") }
      Controls.MenuItem { text: "Bold    Ctrl+B"; enabled: !page.reading; onTriggered: page.format("**") }
      Controls.MenuItem { text: "Italic    Ctrl+I"; enabled: !page.reading; onTriggered: page.format("*") }
      Controls.MenuSeparator {}
      Controls.MenuItem { text: "Undo"; enabled: !page.reading && editor.canUndo; onTriggered: editor.undo() }
      Controls.MenuItem { text: "Redo"; enabled: !page.reading && editor.canRedo; onTriggered: editor.redo() }
    }
  }
  Action {
    id: mode
    anchors.right: parent.right
    anchors.rightMargin: Theme.gap
    text: page.reading ? "Edit" : "Preview"
    onTriggered: page.toggleMode()
  }
  Rectangle {
    y: library.height
    height: 1
    width: parent.width
    color: Theme.rule
  }

  NotebookSidebar {
    id: sidebar
    anchors.top: library.bottom
    anchors.bottom: parent.bottom
    visible: page.sidebarOpen
    width: page.compact ? page.width : 278
    notebook: page.notebook
    pages: pageModel
    current: page.current
    onSelected: (index) => page.selectPage(index)
    onAddPage: page.addPage("", "", "")
  }

  Flickable {
    id: scroll
    anchors.top: library.bottom
    anchors.topMargin: 1
    anchors.bottom: status.top
    visible: !page.compact || !page.sidebarOpen
    readonly property int offset: sidebar.visible && !page.compact ? sidebar.width : 0
    width: Math.min(640, page.width - offset - Theme.gap * 2)
    x: offset + (page.width - offset - width) / 2
    clip: true
    boundsBehavior: Flickable.StopAtBounds
    contentHeight: body.y + body.height + Theme.gap

    TextInput {
      id: heading
      y: Theme.gap * 2
      width: scroll.width
      clip: true
      selectByMouse: true
      readOnly: page.reading
      Accessible.name: "Page title"
      onAccepted: editor.forceActiveFocus()
      onTextEdited: {
        pageModel.setProperty(page.current, "title", text)
        page.session.pages[page.current].title = text
      }
      Text {
        visible: !heading.text
        text: "Untitled"
        color: Theme.muted
        font: heading.font
      }
      color: Theme.ink
      font.family: Theme.serif
      font.pixelSize: 42
    }

    Item {
      id: body
      y: heading.y + heading.height + Theme.gap
      width: scroll.width
      height: Math.max(scroll.height - y, page.reading ? preview.height : editor.contentHeight)

      TextEdit {
        id: editor
        anchors.fill: parent
        visible: !page.reading
        onTextChanged: {
          if (page.current >= 0) {
            pageModel.setProperty(page.current, "body", text)
            page.session.pages[page.current].body = text
          }
        }
        textFormat: TextEdit.PlainText
        wrapMode: TextEdit.Wrap
        selectByMouse: true
        color: Theme.ink
        font.family: Theme.serif
        font.pixelSize: 21
        onCursorRectangleChanged: {
          if (!visible || !activeFocus)
            return
          const top = body.y + cursorRectangle.y
          const bottom = top + cursorRectangle.height
          if (top < scroll.contentY)
            scroll.contentY = top
          else if (bottom > scroll.contentY + scroll.height)
            scroll.contentY = bottom - scroll.height
        }
      }
      MarkdownPreview {
        id: preview
        width: parent.width
        visible: page.reading
        base: page.imageBase
        markdown: visible ? editor.text : ""
        Keys.onDownPressed: scroll.contentY = Math.max(0, Math.min(scroll.contentHeight - scroll.height, scroll.contentY + 48))
        Keys.onUpPressed: scroll.contentY = Math.max(0, scroll.contentY - 48)
      }
    }
  }

  Row {
    id: status
    visible: scroll.visible
    anchors.right: parent.right
    anchors.rightMargin: Theme.gap
    anchors.bottom: parent.bottom
    height: Theme.gap * 1.6
    spacing: Theme.gap
    Text {
      text: confirmation.running ? "Markdown exported" : "Draft only · Export to keep"
      font.family: Theme.mono
      font.pixelSize: Theme.small
      color: Theme.muted
    }
    Text {
      readonly property int count: (editor.text.match(/\S+/g) || []).length
      text: count + (count === 1 ? " word" : " words")
      font: library.font
      color: Theme.muted
    }
  }
}
