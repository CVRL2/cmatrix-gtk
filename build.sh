#!/bin/bash
# cmatrix-gtk build + package. Zero gcc warnings is the gate.
#   ./build.sh          build bin/cmatrix-gtk
#   ./build.sh --deb    also package packaging/cmatrix-gtk_<ver>_all.deb
set -eu
cd "$(dirname "$0")"
VER=0.1.0
B=bin
mkdir -p "$B"

CFLAGS="-O2 -Wall $(pkg-config --cflags gtk4)"
LIBS="$(pkg-config --libs gtk4)"

echo "== build cmatrix-gtk $VER =="
cc $CFLAGS -o "$B/cmatrix-gtk" src/main.c src/glyphs.c src/cmatrix-core.c $LIBS 2> "$B/gcc.log"
if [ -s "$B/gcc.log" ]; then
    echo "WARNINGS — build fails:"; cat "$B/gcc.log"; exit 1
fi
echo "zero warnings, built $B/cmatrix-gtk"

if [ "${1:-}" = "--deb" ]; then
    ST=packaging/staging
    rm -rf "$ST"
    install -D "$B/cmatrix-gtk" "$ST/usr/bin/cmatrix-gtk"
    install -D data/io.github.cvrl2.cmatrix.desktop \
               "$ST/usr/share/applications/io.github.cvrl2.cmatrix.desktop"
    install -D data/io.github.cvrl2.cmatrix.svg \
               "$ST/usr/share/icons/hicolor/scalable/apps/io.github.cvrl2.cmatrix.svg"
    install -D data/io.github.cvrl2.cmatrix.metainfo.xml \
               "$ST/usr/share/metainfo/io.github.cvrl2.cmatrix.metainfo.xml"
    mkdir -p "$ST/DEBIAN"
    IS=$(du -sk "$ST/usr" | cut -f1)
    cat > "$ST/DEBIAN/control" <<EOF
Package: cmatrix-gtk
Version: $VER
Section: universe/misc
Priority: optional
Architecture: $(dpkg --print-architecture)
Installed-Size: $IS
Depends: libc6 (>= 2.38), libgtk-4-1 (>= 4.10), libpango-1.0-0
Maintainer: delta fleet local build <agent@mac01.local>
Description: Digital rain as a native GNOME app (cmatrix simulation core)
 GTK4 frontend linking the curses-free cmatrix simulation core: green ASCII
 rain on black in its own window, own application identity, no terminal.
 Keys: q/Escape close, p pauses, 0-9 set the pace (floored at 2).
 Source: https://github.com/CVRL2/cmatrix-gtk
EOF
    (cd "$ST" && find usr -type f | LC_ALL=C sort | xargs md5sum > DEBIAN/md5sums)
    dpkg-deb --build "$ST" "packaging/cmatrix-gtk_${VER}_$(dpkg --print-architecture).deb" > /dev/null
    echo "deb: packaging/cmatrix-gtk_${VER}_$(dpkg --print-architecture).deb"
    sha256sum "packaging/cmatrix-gtk_${VER}_$(dpkg --print-architecture).deb" > packaging/SHA256SUMS
fi
