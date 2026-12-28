pragma ComponentBehavior: Bound
import QtQuick

Window {
  id: root
  width: 900
  height: 740
  minimumWidth: 380
  minimumHeight: 360
  visible: true
  title: Qt.application.name
  color: Theme.paper

  readonly property int margin: Math.min(72, Math.round(width * 0.065))
  readonly property var notebooks: [
    { name: "Daybook", date: "28 Dec 2026", tint: "#c45c43" },
    { name: "Field notes", date: "24 Dec 2026", tint: "#688468" },
    { name: "Loose ends", date: "18 Dec 2026", tint: "#536fa3" },
    { name: "Morning pages", date: "12 Dec 2026", tint: "#d29a37" },
    { name: "Reading log", date: "03 Dec 2026", tint: "#a96578" },
    { name: "After hours", date: "29 Nov 2026", tint: "#545158" },
    { name: "The long way", date: "16 Nov 2026", tint: "#47878b" },
    { name: "Small things", date: "08 Nov 2026", tint: "#926b4b" }
  ]

  property int opened: -1
  property var drafts: [
    "It was still dark when I put the kettle on. The kitchen window had fogged up, except for a small circle where the latch meets the glass.\n\n## On the walk home\n\nI took the long way past the old cinema. Someone had painted the shutters a deep, almost black **green**.\n\n- Go back with the film camera\n- Pick up the prints from Saturday\n\n*An ordinary Monday, worth keeping.*",
    "## By the river\n\nTwo kingfishers on the same wire.",
    "- Mend the blue shirt\n- Finish the letter to Mira",
    "The first page is always the slowest.",
    "## In the margins\n\nA pencilled question mark in a secondhand book.",
    "The last train rattled the window at eleven.",
    "## Hill road\n\nThree bends beyond the tea shop, the fog lifted.",
    "- A pear wrapped in newspaper\n- The smell of wet stone"
  ]

  readonly property var sampleTitles: [
    "The walk home", "Kingfishers", "Little errands", "First light",
    "Pencilled notes", "Last train", "Hill road", "A pear"
  ]
  readonly property var sessions: drafts.map((body, i) => ({
    current: 0,
    pages: [
      { title: sampleTitles[i], body: body, date: notebooks[i].date },
      { title: "Fragments", body: "", date: "02 Nov 2026" },
      { title: "Ideas", body: "", date: "28 Oct 2026" }
    ]
  }))

  function openNotebook(index: int) {
    if (index < 0)
      return
    library.currentIndex = index
    opened = index
  }

  Loader {
    anchors.fill: parent
    active: root.opened >= 0
    focus: active
    sourceComponent: WritingPage {
      readonly property int draftIndex: root.opened
      notebook: root.notebooks[draftIndex] ?? {}
      Component.onCompleted: loadNotebook(root.sessions[draftIndex])
      onBack: {
        root.opened = -1
        library.forceActiveFocus(Qt.TabFocusReason)
      }
    }
  }

  Column {
    visible: root.opened < 0
    id: page
    anchors.horizontalCenter: parent.horizontalCenter
    width: Math.min(640, root.width - 2 * root.margin)
    y: Theme.gap * 2
    spacing: Theme.gap

    Text {
      text: root.title
      color: Theme.muted
      font.family: Theme.mono
      font.pixelSize: 16
    }

    Text {
      text: "Notebooks"
      color: Theme.ink
      font.family: Theme.serif
      font.pixelSize: 42
      font.letterSpacing: -1
    }

    ListView {
      id: library
      currentIndex: -1
      Keys.onReturnPressed: root.openNotebook(currentIndex)
      Keys.onEnterPressed: root.openNotebook(currentIndex)
      width: page.width
      height: root.height - page.y - y - Theme.gap
      clip: true
      focus: true
      boundsBehavior: Flickable.StopAtBounds
      model: root.notebooks
      delegate: Item {
        id: entry
        required property var modelData
        required property int index
        Rectangle {
          anchors.fill: parent
          color: Theme.rule
          opacity: entry.ListView.isCurrentItem ? 0.55 : 0.3
          visible: hover.hovered || entry.ListView.isCurrentItem
        }
        HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
        TapHandler { onTapped: root.openNotebook(entry.index) }
        width: ListView.view.width
        height: Theme.unit * 8

        Rectangle {
          width: parent.width
          height: 1
          color: Theme.rule
        }
        NotebookIcon {
          id: icon
          anchors.verticalCenter: parent.verticalCenter
          tint: entry.modelData.tint
        }
        Text {
          anchors.left: icon.right
          anchors.leftMargin: Theme.unit * 2
          anchors.right: date.left
          anchors.rightMargin: Theme.unit
          anchors.verticalCenter: parent.verticalCenter
          text: entry.modelData.name
          color: Theme.ink
          font.family: Theme.serif
          font.pixelSize: Theme.title
          elide: Text.ElideRight
        }
        Text {
          id: date
          anchors.right: parent.right
          anchors.verticalCenter: parent.verticalCenter
          text: entry.modelData.date
          color: Theme.muted
          font.family: Theme.mono
          font.pixelSize: Theme.small
        }
      }
    }
  }
}
