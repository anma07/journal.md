# Building journal.md

## Requirements

- A C++20 compiler, CMake 3.21 or newer, Ninja and pkg-config
- Qt 6.5 or newer with Qt Quick, QML, Quick Controls and Quick Dialogs
- The Qt SVG icon plugin for the window icon
- Development packages for libarchive, LibYAML (`yaml-0.1`) and CommonMark (`libcmark`)
- Qt Test for the test suites, enabled by default

## Build and run

From the repository root, run

```sh
cmake -S . -B build -G Ninja
cmake --build build
./build/journal
```

To build without Qt Test, add `-DBUILD_TESTING=OFF` to the first command.

## Install on Linux

After building, install into your account with

```sh
cmake --install build --prefix "$HOME/.local"
```

Launch **journal.md** from the application menu or run `~/.local/bin/journal`. The launcher uses `Exec=journal`, so include `~/.local/bin` in your desktop session’s `PATH`. The installation includes the SVG icon, desktop entry, AppStream metadata and license. It uses the Qt libraries and QML modules installed on the system.

## Build an AppImage

Packaging uses [Qt’s QML deployment tools](https://doc.qt.io/qt-6/qt-generate-deploy-qml-app-script.html) with plugin selection, which requires Qt 6.10 or newer. Install the Qt Wayland and XCB platform plugins, the Qt image format plugins and `mksquashfs` with Zstandard support.

Download the [AppImage type 2 runtime](https://github.com/AppImage/type2-runtime/releases/tag/continuous) for your build machine’s architecture. From the repository root, run

```sh
mkdir -p build
arch=$(uname -m)
curl -fL "https://github.com/AppImage/type2-runtime/releases/download/continuous/runtime-$arch" \
    -o "build/runtime-$arch"
./packaging/build-appimage.sh
./build/journal.md-"$arch".AppImage
```

You can also pass a local runtime path to `./packaging/build-appimage.sh`. The script builds a release binary in `build/appimage/`, stages the installed files and bundles the runtime libraries. The resulting AppImage uses the host’s glibc and graphics drivers. Build on the oldest Linux environment you plan to support and test on each target distribution.

If FUSE is unavailable, run the AppImage with `--appimage-extract-and-run`.

## Checks

```sh
cmake --build build --target journal_qmllint
ctest --test-dir build --output-on-failure
```

The file tests use temporary directories. The clipboard and live editing tests use Qt’s offscreen platform.

To validate the desktop integration without installing into your account, use `desktop-file-utils` and `appstreamcli`.

```sh
cmake --install build --prefix "$PWD/build/local-install"
desktop-file-validate build/local-install/share/applications/io.github.anma07.journal.desktop
appstreamcli validate-tree --no-net --strict build/local-install
```

## Source layout

- `src/main.cpp` starts the Qt application and loads the Journal module.
- `qml/Main.qml` defines the notebook library and opens `qml/WritingPage.qml`.
- `src/core/` coordinates notebook actions and recent locations.
- `src/models/` exposes notebooks and entries to QML.
- `src/editor/` applies live Markdown formatting to the editor’s text layout.
- `src/storage/` handles notebook configuration, entries, images and ZIP archives.
- `CMakeLists.txt` builds the application with embedded QML.

[Back to the application guide](../README.md)
