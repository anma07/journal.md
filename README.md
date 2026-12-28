# journal.md
A minimal journaling application built around Markdown and portable notebooks.

This is a personal experiment in AI-assisted development. The library manages portable notebook folders. The editor is still a prototype.

## Notebooks

- **New** creates a named subfolder inside the parent folder you select. It never adopts an existing directory.
- **Open** expects a notebook folder with a version 1 `notebook.json`, `entries/` and `attachments/`.
- **Edit** changes the display name and colour. The folder stays in place.
- Recent locations are stored locally with QSettings. Open the folder again after moving it.

**Pages are temporary.** Opening a notebook does not scan its entries yet. Use the editor menu to import Markdown or export the current body before quitting. Image links still point to the original files.

## Build and run

Use a C++20 compiler, CMake 3.21 or newer, and Qt 6.5 or newer with Qt Quick
and QML development files and runtime modules. These commands use Ninja.

```sh
cmake -S . -B build -G Ninja
cmake --build build
./build/journal
```

Run QML lint with `cmake --build build --target journal_qmllint`. Run notebook tests with `ctest --test-dir build --output-on-failure`. Tests require Qt Test and can be disabled with `-DBUILD_TESTING=OFF`.

## Layout

- `src/main.cpp` starts the Qt application and loads the Journal module.
- `qml/Main.qml` defines the library and opens the writing view.
- `src/core/` coordinates notebook actions and recent locations.
- `src/models/` exposes the library to QML.
- `src/storage/` validates and saves portable notebook configuration.
- `CMakeLists.txt` builds one executable with embedded QML.
