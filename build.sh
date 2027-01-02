#!/bin/sh
# Builds Stub into build/package, a folder that can be copied anywhere on Linux.
#   sh build.sh            build
#   sh build.sh install    build, and put it in ~/.local for this user
#   sh build.sh release    build, and pack it with the file that updates read
set -eu
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
cd "$here"
zinc=${ZINC:-zinc}
out=$here/build/package
rm -rf "$out"
mkdir -p "$out/fonts"
# Built for size, without the parts of the libraries that Stub does not use. It
# is half as large as -O3 and as fast.
"$zinc" build --offline . -O2 --link-arg -Os \
    --link-arg -ffunction-sections --link-arg -fdata-sections \
    --link-arg -Wl,--gc-sections --link-arg -Wl,--as-needed -o "$here/build/program"
strip -o "$out/stub" "$here/build/program"
rm -f "$here"/build/program*
cp fonts/* "$out/fonts/"
cp stub.svg stub.desktop "$out/"
echo "Built $out ($(du -sh "$out" | cut -f1))"

case ${1:-} in
install)
    share=${XDG_DATA_HOME:-$HOME/.local/share}
    mkdir -p "$HOME/.local/lib" "$HOME/.local/bin" "$share/applications" "$share/icons/hicolor/scalable/apps"
    rm -rf "$HOME/.local/lib/stub"
    cp -r "$out" "$HOME/.local/lib/stub"
    ln -sfn "$HOME/.local/lib/stub/stub" "$HOME/.local/bin/stub"
    cp stub.desktop "$share/applications/stub.desktop"
    sed -i "s|^Exec=stub|Exec=$HOME/.local/lib/stub/stub|" "$share/applications/stub.desktop"
    cp "$out/stub.svg" "$share/icons/hicolor/scalable/apps/stub.svg"
    echo "Installed. Start it from the menu, or with $HOME/.local/bin/stub"
    ;;
release)
    version=$(sed -n "s/^pub str version = '\(.*\)'/\1/p" src/windows.zn)
    pack=build/stub-linux-x64.tar.gz
    tar -C build --transform 's/^package/stub/' -czf "$pack" package
    {
        echo "version $version"
        echo "sha256 $(sha256sum "$pack" | cut -d' ' -f1)"
        echo "size $(stat -c %s "$pack")"
        cat news.txt
    } > build/stub-linux.txt
    echo "Put $pack and build/stub-linux.txt in the GitHub release with the tag stub."
    ;;
esac
