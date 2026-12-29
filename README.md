# journal.md
A minimal journaling application built around Markdown and portable notebooks.

This is a personal experiment in AI-assisted development. The library manages portable notebook folders.

## Notebooks

- **New** creates a named notebook under `journal.md` in your system Documents folder by default. Use **Change…** to choose a different parent folder. The app remembers it on this device after successful creation. Opening or editing a notebook leaves that preference unchanged.
- **Open** expects a notebook folder with a version 1 `notebook.json`, `entries/` and `attachments/`.
- **Edit** changes the display name and colour. The folder stays in place.
- journal.md reopens the last notebook on startup. If it’s unavailable, the library opens instead. Recent locations are stored locally with QSettings. Open the folder again after moving it.

## Journal entries

An empty notebook opens with one **Untitled** draft in the sidebar. Opening it creates no file. Start typing or choose **New page** (Ctrl+N) to use that draft. Each page is a UTF-8 Markdown file in `entries/` with YAML front matter containing a UUID, a single-line title and an ISO 8601 creation timestamp. Changing the title leaves the filename and creation date intact.

- Right-click a page in the sidebar and choose **Edit date…** or press Ctrl+D for the open page. Pick a calendar day or type YYYY-MM-DD. Backdating sets the optional YAML field `journal_date` and leaves the creation timestamp unchanged.
- Ctrl+S saves. The editor also saves after 1.5 seconds of inactivity, when switching pages, and on exit.
- **Delete page** moves the file into the notebook’s `.trash/` directory. Choose **Restore page** and select an entry to recover it. Attachments are left alone.
- If the file changes externally, saving stops and keeps your draft open. **Save as new page** copies the current title and body into a new entry. You can also export the body elsewhere before discarding edits.
- **Import Markdown** copies a file’s text into a new page. Ctrl+Shift+S exports the Markdown body. Existing links in imported or exported Markdown are left as written.
- Files without supported front matter are reported and left untouched. Reopen the notebook to rescan after external edits.

## Navigation and appearance

Search is local to the open notebook. It checks titles and Markdown text, including the active draft. Use the arrow keys and Enter to open a result. The calendar marks days with entries, using the journal date shown in the sidebar. Pages without an explicit date use their local creation date. Select a day to filter the results or choose **All dates** to clear the filter.

Choose **Menu → Navigate & view** in the editor. The library also has a theme switch. The light or dark preference is saved on this device.

| Shortcut | Action |
| --- | --- |
| Ctrl+D | Edit the current page’s date |
| Ctrl+F | Search the notebook |
| Ctrl+Shift+C | Open the calendar |
| Ctrl+Shift+L | Switch light and dark themes |
| F11 | Toggle focus mode |
| Escape | Close search, exit focus mode or return to the library |
| Ctrl+N | New notebook in the library or new page in the editor |
| Ctrl+O | Open a notebook in the library or import Markdown in the editor |
| Ctrl+E | Toggle Markdown preview |

## Images

In the writing area, choose **Menu → Insert image**, paste with Ctrl+V, or drop local files. PNG, JPEG, GIF, WebP and BMP files are copied unchanged. Clipboard pixels are saved as PNG. Use Ctrl+E to preview the images.

Each inserted image gets a unique filename under `attachments/`. The entry uses a relative link such as `![Image](../attachments/example.png)`. Move the entire notebook to keep links working. Exporting just the Markdown body does not bundle attachments. Undoing an insertion or deleting a page leaves its images in place.

## Build and run

Use a C++20 compiler, CMake 3.21 or newer, and Qt 6.5 or newer with Qt Quick
and QML development files and runtime modules, pkg-config and LibYAML development files (yaml-0.1). These commands use Ninja.

```sh
cmake -S . -B build -G Ninja
cmake --build build
./build/journal
```

## Verification

The notebook, entry, Markdown and image suites use temporary directories. The clipboard tests use Qt’s offscreen platform. Tests require Qt Test and can be disabled with `-DBUILD_TESTING=OFF`.

```sh
cmake --build build --target journal_qmllint
ctest --test-dir build --output-on-failure
```

Entry saves validate the generated Markdown and metadata before replacing the original file. Unchanged bodies retain their line endings, and editing a title preserves unrelated YAML fields and comments. Export outside notebook entry and trash folders to avoid replacing an entry with its body alone.

Conflict checks compare the file with the last loaded version before replacement. Avoid simultaneous writes to the same file from different programs. Keep a backup of the whole notebook, including attachments and hidden files.

## Layout

- `src/main.cpp` starts the Qt application and loads the Journal module.
- `qml/Main.qml` defines the library and opens the writing view.
- `src/core/` coordinates notebook actions and recent locations.
- `src/models/` exposes notebooks and entries to QML.
- `src/storage/` validates and saves portable notebook configuration and Markdown entries.
- `CMakeLists.txt` builds one executable with embedded QML.
