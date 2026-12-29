#!/bin/sh
set -eu

root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
arch=$(uname -m)
runtime=${1:-"$root/build/runtime-$arch"}
if [ ! -r "$runtime" ]; then
    echo "Provide the AppImage type 2 runtime for $arch. See docs/building.md." >&2
    exit 1
fi

build="$root/build/appimage"
cmake -S "$root" -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_LIBDIR=lib -DBUILD_TESTING=OFF -DJOURNAL_APPIMAGE=ON -DQT_DEPLOY_FORCE_ADJUST_RPATHS=OFF
cmake --build "$build" --parallel "${CMAKE_BUILD_PARALLEL_LEVEL:-4}"

# Stage only installed files. Never package the source tree or a previous build.
stage=$(mktemp -d "$build/stage.XXXXXX")
trap 'rm -rf -- "$stage"' EXIT
appdir="$stage/AppDir"
cmake --install "$build" --prefix "$appdir/usr"
install -m 755 "$root/packaging/AppRun" "$appdir/AppRun"
id=io.github.anma07.journal
ln -s "usr/share/applications/$id.desktop" "$appdir/$id.desktop"
ln -s "usr/share/icons/hicolor/scalable/apps/$id.svg" "$appdir/$id.svg"
ln -s "$id.svg" "$appdir/.DirIcon"

# A type 2 AppImage is the runtime followed by the SquashFS filesystem.
mksquashfs "$appdir" "$stage/payload" -noappend -all-root -comp zstd -no-progress
output="$root/build/journal.md-$arch.AppImage"
cat "$runtime" "$stage/payload" > "$stage/image"
chmod 755 "$stage/image"
mv "$stage/image" "$output"
echo "Created $output"
