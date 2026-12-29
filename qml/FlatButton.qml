import QtQuick
import QtQuick.Controls as Controls

Controls.AbstractButton {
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
