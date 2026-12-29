pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Dialogs
import QtQuick.Controls as Controls

FocusScope {
  id: page
  required property var notebook
  property bool focusedWriting: false
  property bool reading: false
  property bool sidebarOpen: !compact
  readonly property bool compact: width < 740
  property bool loading: false
  readonly property bool shortcutsEnabled: !finder.visible && !dateDialog.visible && !sidebar.menuOpen
  signal back()
  signal exportNotebook()

  function flush(): bool {
    EditorCommands.commitInput()
    return pageModel.save()
  }

  function leave() {
    if (flush())
      back()
  }

  Component.onCompleted: pageModel.openNotebook(notebook.location)

  EntryModel {
    id: pageModel
    onLoaded: {
      page.loading = true
      confirmation.stop()
      heading.text = title
      editor.text = pageModel.body
      // Keep a leading photo visible when reopening an entry.
      const firstPhoto = editor.text.match(/^!\[.*\]\(.*\)[ \t]*(\n|$)/)
      editor.cursorPosition = firstPhoto ? firstPhoto[0].length : 0
      scroll.contentY = 0
      page.loading = false
      page.reading = false
      if (page.compact && page.width > 0)
        page.sidebarOpen = false
      if ((!title && !pageModel.body) || (firstPhoto && !firstPhoto[1]))
        heading.forceActiveFocus()
      else
        editor.forceActiveFocus()
    }
    onProblem: (message) => {
      failure.text = message
      failure.open()
    }
  }

  Controls.Dialog {
    id: trash
    anchors.centerIn: parent
    width: Math.min(page.width - Theme.gap, 420)
    title: "Restore a deleted page"
    modal: true
    standardButtons: Controls.Dialog.Close
    contentItem: ListView {
      implicitHeight: Math.min(page.height / 2, contentHeight)
      clip: true
      model: pageModel.deleted
      delegate: Controls.ItemDelegate {
        required property int index
        required property string modelData
        width: ListView.view.width
        text: modelData
        onClicked: {
          trash.close()
          pageModel.recover(index)
        }
      }
    }
  }
  MessageDialog {
    id: discard
    title: "Leave without saving?"
    text: "Discard your unsaved changes and return to the library? This cannot be undone."
    buttons: MessageDialog.Discard | MessageDialog.Cancel
    onButtonClicked: (button) => {
      if (button === MessageDialog.Discard)
        page.back()
    }
  }
  MessageDialog {
    id: confirmDelete
    title: "Delete page?"
    text: "Move this page to the notebook trash? You can restore it from the menu."
    buttons: MessageDialog.Yes | MessageDialog.Cancel
    onButtonClicked: (button) => {
      if (button === MessageDialog.Yes)
        pageModel.removeCurrent()
    }
  }

  function format(marker: string) {
    const source = live.source()
    let start = editor.selectionStart
    let end = editor.selectionEnd
    if (marker.startsWith("#")) {
      const line = source.slice(0, start).lastIndexOf("\n") + 1
      const prefix = source.slice(line, line + 7).match(/^#{1,6} /)?.[0] ?? ""
      const replacement = prefix === marker ? "" : marker
      EditorCommands.replace(editor.textDocument, line, line + prefix.length, replacement)
      editor.cursorPosition = Math.max(line, end - prefix.length) + replacement.length
      return
    }

    // A selection can include the asterisks or sit just inside them.
    function hasStyle(inside) {
      let count = 0
      while (count < 3) {
        const left = inside ? start + count : start - count - 1
        const right = inside ? end - count - 1 : end + count
        if (left >= right || source[left] !== "*" || source[right] !== "*")
          break
        ++count
      }
      return marker === "**" ? count >= 2 : count === 1 || count === 3
    }

    const selected = source.slice(start, end)
    let replacement = selected
    let offset = 0
    if (hasStyle(true)) {
      replacement = selected.slice(marker.length, -marker.length)
    } else if (hasStyle(false)) {
      start -= marker.length
      end += marker.length
    } else {
      replacement = marker + selected + marker
      offset = marker.length
    }
    EditorCommands.replace(editor.textDocument, start, end, replacement)
    editor.forceActiveFocus()
    editor.select(start + offset, start + replacement.length - offset)
  }

  function exportFile(url: url) {
    if (!pageModel.canExport(url)) {
      failure.text = "Choose a location outside the entry and trash folders."
      failure.open()
      return
    }
    EditorCommands.commitInput()
    const error = MarkdownFiles.write(url, pageModel.markdown())
    if (error) {
      failure.text = error
      failure.open()
    } else {
      confirmation.restart()
    }
  }

  MessageDialog { id: failure; title: "Journal entry" }
  FileDialog {
    id: importer
    title: "Import as a new page"
    nameFilters: ["Markdown (*.md *.markdown)"]
    onAccepted: pageModel.importPage(selectedFile)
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

  FileDialog {
    id: picker
    title: "Insert images"
    fileMode: FileDialog.OpenFiles
    nameFilters: ["Images (*.png *.jpg *.jpeg *.webp *.gif *.bmp)"]
    onAccepted: images.insertFiles(selectedFiles)
  }

  function toggleMode() {
    reading = !reading
    if (reading)
      preview.forceActiveFocus()
    else
      editor.forceActiveFocus()
  }

  Shortcut { sequence: "Ctrl+E"; enabled: page.shortcutsEnabled; onActivated: page.toggleMode() }
  FindPage { id: finder; pages: pageModel }
  EntryDateDialog { id: dateDialog; pages: pageModel }
  Shortcut {
    sequence: "Ctrl+D"
    enabled: page.shortcutsEnabled && pageModel.current >= 0
    onActivated: dateDialog.show(pageModel.current)
  }

  Shortcut { sequence: "Ctrl+F"; enabled: page.shortcutsEnabled; onActivated: finder.show(false) }
  Shortcut { sequence: "Ctrl+Shift+C"; enabled: page.shortcutsEnabled; onActivated: finder.show(true) }
  Shortcut { sequence: "F11"; enabled: page.shortcutsEnabled; onActivated: page.focusedWriting = !page.focusedWriting }
  Shortcut {
    sequence: "Escape"
    enabled: page.shortcutsEnabled && !menu.visible && !trash.visible
    onActivated: {
      if (page.focusedWriting)
        page.focusedWriting = false
      else
        page.leave()
    }
  }

  Shortcut { sequence: "Ctrl+O"; enabled: page.shortcutsEnabled; onActivated: importer.open() }
  Shortcut { sequence: "Ctrl+S"; enabled: page.shortcutsEnabled; onActivated: page.flush() }
  Shortcut { sequence: "Ctrl+Shift+S"; enabled: page.shortcutsEnabled; onActivated: exporter.open() }
  Shortcut { sequence: "Ctrl+N"; enabled: page.shortcutsEnabled; onActivated: pageModel.newPage("", "") }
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
    visible: !page.focusedWriting
    x: Theme.gap
    text: "← Notebooks"
    onTriggered: page.leave()
  }
  Action {
    visible: !page.focusedWriting
    anchors.left: library.right
    anchors.leftMargin: Theme.gap
    text: page.sidebarOpen ? (page.compact ? "Close" : "Hide pages") : "Pages"
    onTriggered: page.sidebarOpen = !page.sidebarOpen
  }
  Action {
    anchors.horizontalCenter: parent.horizontalCenter
    visible: !page.focusedWriting && page.width >= 590
    text: "Search"
    onTriggered: finder.show(false)
  }
  Action {
    id: commands
    anchors.right: mode.left
    anchors.rightMargin: Theme.gap
    visible: scroll.visible && !page.focusedWriting
    text: "Menu"
    onTriggered: menu.open()
    Controls.Menu {
      id: menu
      y: commands.height
      x: commands.width - width
      Controls.Menu {
        title: "Navigate & view"
        Controls.MenuItem { text: "Search    Ctrl+F"; onTriggered: finder.show(false) }
        Controls.MenuItem { text: "Calendar    Ctrl+Shift+C"; onTriggered: finder.show(true) }
        Controls.MenuItem { text: "Focus mode    F11"; onTriggered: page.focusedWriting = true }
        Controls.MenuItem {
          text: (Theme.dark ? "Light" : "Dark") + " theme    Ctrl+Shift+L"
          onTriggered: Theme.dark = !Theme.dark
        }
      }
      Controls.MenuItem { text: "New page    Ctrl+N"; onTriggered: pageModel.newPage("", "") }
      Controls.MenuItem {
        text: "Edit date…    Ctrl+D"
        enabled: pageModel.current >= 0
        onTriggered: dateDialog.show(pageModel.current)
      }
      Controls.MenuItem { text: "Save    Ctrl+S"; onTriggered: page.flush() }
      Controls.MenuItem { text: "Save as new page"; onTriggered: pageModel.saveCopy() }
      Controls.MenuItem {
        text: "Discard edits and leave…"
        visible: pageModel.saveFailed
        height: visible ? implicitHeight : 0
        onTriggered: discard.open()
      }
      Controls.MenuItem { text: "Delete page…"; enabled: pageModel.current >= 0; onTriggered: confirmDelete.open() }
      Controls.MenuItem { text: "Restore page…"; enabled: pageModel.deleted.length > 0; onTriggered: trash.open() }
      Controls.MenuItem { text: "Import Markdown…    Ctrl+O"; onTriggered: importer.open() }
      Controls.MenuItem { text: "Export Markdown…    Ctrl+Shift+S"; onTriggered: exporter.open() }
      Controls.MenuItem { text: "Export notebook ZIP…"; onTriggered: page.exportNotebook() }
      Controls.MenuSeparator {}
      Controls.MenuItem { text: "Insert image…"; enabled: !page.reading; onTriggered: picker.open() }
      Controls.MenuItem {
        text: "Paste image"
        enabled: !page.reading
        onTriggered: {
          if (!images.paste()) {
            failure.text = "Copy an image or a local image file first."
            failure.open()
          }
        }
      }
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
    text: page.focusedWriting ? "Exit focus" : page.reading ? "Edit" : "Preview"
    color: page.focusedWriting ? Theme.muted : Theme.ink
    onTriggered: {
      if (page.focusedWriting)
        page.focusedWriting = false
      else
        page.toggleMode()
    }
  }
  Rectangle {
    visible: !page.focusedWriting
    y: library.height
    height: 1
    width: parent.width
    color: Theme.rule
  }

  NotebookSidebar {
    id: sidebar
    anchors.top: library.bottom
    anchors.bottom: parent.bottom
    visible: page.sidebarOpen && !page.focusedWriting
    width: page.compact ? page.width : 278
    notebook: page.notebook
    pages: pageModel
    current: pageModel.current
    onSelected: (index) => pageModel.selectPage(index)
    onEditDate: (index) => dateDialog.show(index)
    onRenamePage: {
      page.reading = false
      if (page.compact)
        page.sidebarOpen = false
      scroll.contentY = 0
      heading.forceActiveFocus()
      heading.selectAll()
    }
    onDeletePage: confirmDelete.open()
    onAddPage: pageModel.newPage("", "")
  }

  Flickable {
    id: scroll
    anchors.top: library.bottom
    anchors.topMargin: 1
    anchors.bottom: status.top
    visible: !page.compact || !sidebar.visible
    readonly property int offset: sidebar.visible && !page.compact ? sidebar.width : 0
    width: Math.min(640, page.width - offset - Theme.gap * 2)
    x: offset + (page.width - offset - width) / 2
    clip: true
    boundsBehavior: Flickable.StopAtBounds
    contentHeight: writingArea.y + writingArea.height + Theme.gap

    TextInput {
      id: heading
      y: Theme.gap * 2
      width: scroll.width
      clip: true
      selectByMouse: true
      readOnly: page.reading
      Accessible.name: "Page title"
      onAccepted: editor.forceActiveFocus()
      onTextEdited: pageModel.edit(text, pageModel.body)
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
      id: writingArea
      y: heading.y + heading.height + Theme.gap
      width: scroll.width
      height: Math.max(scroll.height - y, page.reading ? preview.height : editor.contentHeight)

      TextEdit {
        id: editor
        LiveMarkdown {
          id: live
          muted: Theme.muted
          codeBackground: Theme.rule
          mono: Theme.mono
          caret: editor.activeFocus ? editor.cursorPosition : -1
          Component.onCompleted: attach(editor.textDocument)
          onSourceEdited: (text) => {
            if (!page.loading)
              pageModel.edit(heading.text, text)
          }
        }
        anchors.fill: parent
        visible: !page.reading
        Keys.onPressed: (event) => {
          if (event.matches(StandardKey.Paste))
            event.accepted = images.paste()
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
          const top = writingArea.y + cursorRectangle.y
          const bottom = top + cursorRectangle.height
          if (top < scroll.contentY)
            scroll.contentY = top
          else if (bottom > scroll.contentY + scroll.height)
            scroll.contentY = bottom - scroll.height
        }
      }
      Repeater {
        model: live.imageLines.length
        delegate: Image {
          id: photo
          required property int index
          readonly property var line: live.imageLines[index]
          readonly property string path: line?.path ?? ""
          source: path ? MarkdownFiles.notebookImage(pageModel.base, path) : ""
          asynchronous: true
          sourceSize.width: 1280
          fillMode: Image.PreserveAspectFit
          width: editor.width
          y: line?.rect.y ?? 0
          height: line?.rect.height ?? 0
          visible: editor.visible && photo.status === Image.Ready && (line?.visible ?? false)

          // Leave the Markdown visible until the file has decoded successfully.
          readonly property int space: photo.status === Image.Ready && implicitWidth > 0
            ? Math.ceil(Math.min(420, width * implicitHeight / implicitWidth)) : 0
          function resizeLine() {
            if (line && line.height !== space)
              live.setImageHeight(line.position, path, space)
          }
          onSpaceChanged: Qt.callLater(resizeLine)
          onLineChanged: Qt.callLater(resizeLine)
          TapHandler {
            onTapped: {
              editor.forceActiveFocus()
              editor.cursorPosition = photo.line.position
            }
          }
        }
      }
      ImageInput {
        id: images
        anchors.fill: parent
        visible: !page.reading
        base: pageModel.base
        onInserted: (markdown, position, dropped) => {
          const start = dropped ? editor.positionAt(position.x, position.y) : editor.selectionStart
          const end = dropped ? start : editor.selectionEnd
          const before = editor.text.slice(0, start)
          const after = editor.text.slice(end)
          const prefix = !before || before.endsWith("\n\n") ? "" : before.endsWith("\n") ? "\n" : "\n\n"
          const suffix = after.startsWith("\n\n") ? "" : after.startsWith("\n") ? "\n" : "\n\n"
          const insertion = prefix + markdown + suffix
          EditorCommands.replace(editor.textDocument, start, end, insertion)
          editor.cursorPosition = start + insertion.length
          editor.forceActiveFocus()
        }
        onProblem: (message) => {
          failure.text = message
          failure.open()
        }
        Rectangle {
          anchors.fill: parent
          visible: images.hovering
          color: Theme.rule
          opacity: 0.5
        }
      }
      MarkdownPreview {
        id: preview
        width: parent.width
        visible: page.reading
        base: pageModel.base.toString()
        markdown: visible ? editor.text : ""
        Keys.onDownPressed: scroll.contentY = Math.max(0, Math.min(scroll.contentHeight - scroll.height, scroll.contentY + 48))
        Keys.onUpPressed: scroll.contentY = Math.max(0, scroll.contentY - 48)
      }
    }
  }

  Row {
    id: status
    visible: scroll.visible && (!page.focusedWriting || pageModel.saveFailed)
    anchors.right: parent.right
    anchors.rightMargin: Theme.gap
    anchors.bottom: parent.bottom
    height: Theme.gap * 1.6
    spacing: Theme.gap
    Text {
      text: confirmation.running ? "Markdown exported" : pageModel.status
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
