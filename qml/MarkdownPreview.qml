pragma ComponentBehavior: Bound
import QtQuick

Column {
  id: preview
  required property string markdown
  required property string base
  spacing: Theme.unit * 2

  // Keep standalone local images within the writing column.
  Repeater {
    model: preview.markdown.split(/^!\[[^\]]*\]\(([^\n)]+)\)\s*$/gm)
    Item {
      id: block
      required property string modelData
      required property int index
      readonly property bool photo: index % 2 === 1
      width: preview.width
      visible: modelData.trim().length > 0
      height: photo && image.status === Image.Ready ? image.height : copy.contentHeight
      Image {
        id: image
        width: parent.width
        height: implicitWidth ? width * implicitHeight / implicitWidth : 0
        source: block.photo ? MarkdownFiles.localImage(preview.base, block.modelData) : ""
        sourceSize.width: 1400
        asynchronous: true
        fillMode: Image.PreserveAspectFit
      }
      TextEdit {
        id: copy
        width: parent.width
        readOnly: true
        selectByMouse: true
        textFormat: block.photo ? TextEdit.PlainText : TextEdit.MarkdownText
        text: !block.photo ? block.modelData.trim()
              : image.status === Image.Error || image.status === Image.Null ? "Image unavailable: " + block.modelData
              : image.status === Image.Loading ? "Loading image…" : ""
        wrapMode: TextEdit.Wrap
        color: Theme.ink
        font.family: Theme.serif
        font.pixelSize: 21
      }
    }
  }
}
