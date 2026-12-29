# journal.md

A quiet space for your thoughts.

journal.md is a minimal, local-first desktop journal for writing in Markdown.

![journal.md screenshot](docs/journal.png)

## Why journal.md?

I like the simplicity and portability of Markdown, particularly Obsidian's approach to storing notes as local files. However, I wanted something more minimal, built specifically for journaling.

## Features

- **Notebooks** · Keep different parts of your life in separate notebooks.
- **Live Markdown** · See your formatting as you write.
- **Images** · Drag, drop or paste photographs directly into your entries.
- **Calendar** · Revisit memories by date.
- **Search** · Find entries by their titles or contents.
- **Focus mode** · Hide the interface and just write.
- **Light and dark themes** · Switch between them whenever you like.
- **Autosave** · Your writing is saved as you go.
- **Import and export** · Bring in Markdown files, move notebooks and create ZIP backups.

Everything works offline.

## Installation

### Linux

Download the AppImage from the [latest release](../../releases/latest), make it executable and run it.

```bash
chmod +x journal*.AppImage
./journal*.AppImage
```

You can also make it executable through your file manager.

### Build from source

journal.md is built using C++, Qt 6, QML and CMake.

See the [build and installation guide](docs/building.md) for dependencies and instructions.

## Your journal belongs to you

Every notebook is simply a folder on your computer. Every entry is a Markdown file that you can open in any text editor.

A notebook looks something like this:

```text
Field notes/
├── notebook.json
├── entries/
│   ├── first-rain.md
│   └── somewhere-new.md
└── attachments/
    └── photograph.jpg
```

There is no proprietary storage format or database keeping your writing locked inside the application.

You can move, copy, back up or export your notebooks whenever you like.

Note that notebooks and exported backups are not encrypted.

## Keyboard shortcuts

| Shortcut | Action |
| --- | --- |
| Ctrl + N | New notebook or entry |
| Ctrl + S | Save |
| Ctrl + F | Search |
| Ctrl + B | Bold |
| Ctrl + I | Italic |
| Ctrl + Shift + C | Calendar |
| Ctrl + Shift + L | Switch theme |
| Ctrl + Shift + S | Export entry |
| F11 | Focus mode |

## About this project

journal.md is a personal project which I made using LLMs

I primarily built it because I wanted a journal that I would enjoy using myself. If someone else finds it useful too, that's a bonus :)

## License

[MIT](LICENSE)
