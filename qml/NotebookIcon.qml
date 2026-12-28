import QtQuick

Rectangle {
  id: book
  required property color tint
  width: 22
  height: 28
  radius: 2
  color: tint

  Rectangle {
    x: 3
    width: 1
    height: parent.height - 3
    color: Qt.darker(book.tint, 1.35)
  }
  Rectangle {
    x: 8
    y: 5
    width: 10
    height: 4
    color: Theme.paper
  }
  Rectangle {
    x: 2
    y: parent.height - 4
    width: parent.width - 2
    height: 3
    radius: 1
    color: Theme.paper
  }
}
