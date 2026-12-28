# journal.md
A minimal journaling application built around Markdown and portable notebooks.

This is a personal experiment in AI-assisted development. Phase 0 opens an empty window.

## Build and run

Use a C++20 compiler, CMake 3.21 or newer, and Qt 6.5 or newer with Qt Quick
and QML development files and runtime modules. These commands use Ninja.

```sh
cmake -S . -B build -G Ninja
cmake --build build
./build/journal
```

Run QML lint with `cmake --build build --target journal_qmllint`.

## Layout

- `src/main.cpp` starts the Qt application and loads the Journal module.
- `qml/Main.qml` defines the window.
- `CMakeLists.txt` builds one executable with embedded QML.
