# journal.md
A minimal journaling application built around Markdown and portable notebooks.

This is a personal experiment in AI-assisted development. The library manages portable notebook folders.

## Notebooks

- **New** creates a named notebook under `journal.md` in your system Documents folder by default. Use **Change…** to choose a different parent folder. The app remembers it on this device after successful creation. Opening or editing a notebook leaves that preference unchanged.
- **Open** expects a notebook folder with a version 1 `notebook.json`, `entries/` and `attachments/`.
- **Edit** changes the display name and colour. The folder stays in place.
- journal.md reopens the last notebook on startup. If it’s unavailable, the library opens instead. Recent locations are stored locally with QSettings. Open the folder again after moving it.

## Notebook ZIPs

- **Menu → Export notebook ZIP…** saves pending edits and writes an ordinary, unencrypted ZIP outside the notebook. It contains the entire folder, including attachments, hidden files and **deleted pages in `.trash/`**.
- **Import ZIP…** in the library accepts a version 1 notebook at the ZIP root or inside a single enclosing folder. It requires `notebook.json`, `entries/` and `attachments/`. The app validates a temporary copy before opening it.
- Imports use your notebook creation folder. The folder name comes from the ZIP filename, with a number added if necessary. Existing notebooks and the source ZIP stay untouched.
- ZIPs are limited to 10,000 items and 2 GiB uncompressed, with a 32 MiB limit per Markdown or notebook configuration file. Encrypted archives, symbolic links, unsafe paths and malformed entry metadata are rejected.

## Journal entries

An empty notebook opens with one **Untitled** draft in the sidebar. Opening it creates no file. Start typing or choose **New page** (Ctrl+N) to use that draft. Each page is a UTF-8 Markdown file in `entries/` with YAML front matter containing a UUID, a single-line title and an ISO 8601 creation timestamp. Changing the title leaves the filename and creation date intact.

- Right-click a page in the sidebar or press Shift+F10 on a focused row to rename, duplicate, date or delete it. **Rename** selects the title for editing. **Duplicate** gives the copy a new ID and preserves its date, custom metadata and image links.
- Choose **Edit date…** or press Ctrl+D for the open page. Pick a calendar day or type YYYY-MM-DD. Backdating sets the optional YAML field `journal_date` and leaves the creation timestamp unchanged.
- Ctrl+S saves. The editor also saves after 1.5 seconds of inactivity, when switching pages, and on exit.
- **Delete page** moves the file into the notebook’s `.trash/` directory. Choose **Restore page** and select an entry to recover it. Attachments are left alone.
- If the file changes externally, saving stops and keeps your draft open. **Save as new page** copies the current title and body into a new entry. You can also export the body elsewhere before discarding edits.
- **Import Markdown** copies a file into a new page with a fresh ID. Ctrl+Shift+S exports the Markdown body. Existing links in imported or exported Markdown are left as written.
- Both Markdown and ZIP imports give plain UTF-8 Markdown files a title from the filename, today’s local date and a new ID. Existing journal.md front matter is validated. A leading `---` is treated as the start of a metadata header.
- Opening a folder directly leaves files without supported front matter untouched and reports them. Reopen the notebook to rescan after external edits.

## Writing in Markdown

Headings, bold, italics, quotes, links and code are styled while you type. Move the cursor onto a line to see its Markdown markers. Moving away hides heading prefixes, emphasis markers, inline backticks and link destinations. The editor keeps the original Markdown for saving, copying and undo.

Live formatting works one line at a time, with support for fenced code blocks across lines. Use Ctrl+E for the full Markdown preview.

## Navigation and appearance

Search is local to the open notebook. It checks titles and Markdown text, including the active draft. Use the arrow keys and Enter to open a result. The calendar marks days with entries, using the journal date shown in the sidebar. Pages without an explicit date use their local creation date. Select a day to filter the results or choose **All dates** to clear the filter.

Choose **Menu → Navigate & view** in the editor. The library also has a theme switch. The light or dark preference is saved on this device.

| Shortcut | Action |
| --- | --- |
| Ctrl+B / Ctrl+I | Toggle bold or italic |
| Ctrl+1 / Ctrl+2 / Ctrl+3 | Toggle a heading level |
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

In the writing area, choose **Menu → Insert image**, paste with Ctrl+V, or drop local files. PNG, JPEG, GIF, WebP and BMP files are copied unchanged. Clipboard pixels are saved as PNG.

An image on its own line appears directly in the editor. Click it or move the cursor onto its line to edit the Markdown link. Move to another line to show the image again. The editor only loads relative links to files inside the notebook. Missing images and external links stay visible as Markdown.

Each inserted image gets a unique filename under `attachments/`. The entry uses a relative link such as `![Image](../attachments/example.png)`. Move the entire notebook to keep links working. Exporting just the Markdown body does not bundle attachments. Undoing an insertion or deleting a page leaves its images in place.

## Build and run

Use a C++20 compiler, CMake 3.21 or newer, and Qt 6.5 or newer with Qt Quick
and QML development files and runtime modules, pkg-config, and development files for libarchive, LibYAML (`yaml-0.1`) and CommonMark (`libcmark`). These commands use Ninja.

```sh
cmake -S . -B build -G Ninja
cmake --build build
./build/journal
```

## Verification

The notebook, entry, Markdown and image suites use temporary directories. The clipboard and live editing tests use Qt’s offscreen platform. Tests require Qt Test and can be disabled with `-DBUILD_TESTING=OFF`.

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
- `src/editor/` applies live Markdown formatting to the editor’s text layout.
- `src/models/` exposes notebooks and entries to QML.
- `src/storage/` validates and saves portable notebook configuration and Markdown entries.
- `CMakeLists.txt` builds one executable with embedded QML.
