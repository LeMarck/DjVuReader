#!/usr/bin/env bash
# Build the decoder and its JPEG dependency for the same target as the app.
set -euo pipefail
: "${MACOSX_DEPLOYMENT_TARGET:?Set the macOS deployment target}"
prefix=$PWD/deps
mkdir -p "$prefix"
cd "$prefix"

fetch() {
    if [[ ! -f $2 ]]; then
        curl -fsSL --retry 3 --connect-timeout 15 --max-time 300 "$1" -o "$2.tmp"
        mv "$2.tmp" "$2"
    fi
    echo "$3  $2" | shasum -a 256 -c -
    tar xf "$2" -C "${4:-.}"
}

# Official Qt universal binaries. Check the exact SDK archives before extraction.
mkdir -p qt
qt_archive() {
    local base=https://ftp.fau.de/qtproject/online/qtsdkrepository/mac_x64/desktop/qt6_6121/qt6_6121/qt.qt6.6121.clang_64
    fetch "$base/6.12.1-0-202611180803$1-MacOS-MacOS_26-Clang-MacOS-MacOS_26-X86_64-ARM64.7z" "$1.7z" "$2" qt
}
qt_archive qtbase e62976c77ce878b1aa04eac204a5e77eafe08cba7aae7fbf545f00b7df12978c
qt_archive qtdeclarative 08f53c1a370e2f86f9bc5f7c6b4987b385069f1573fc20555208b54040415106
qt_archive qtsvg ea786535052c13deea2a54124572df363a5c29d4de0908995f13ce2130df3860
printf '[Paths]\nPrefix=..\n' >qt/bin/qt.conf

fetch https://www.ijg.org/files/jpegsrc.v9f.tar.gz jpeg.tar.gz \
    04705c110cb2469caa79fb71fba3d7bf834914706e9641a4589485c1f832565b
fetch https://downloads.sourceforge.net/project/djvu/DjVuLibre/3.5.30/djvulibre-3.5.30.tar.gz dj.tar.gz \
    ee5e457d4cfebe566f94b99e5e3d3cc7f5c79ddb741c2ac2ba2e456f00329644
(
    cd jpeg-9f
    ./configure --prefix="$prefix" --disable-shared
    make -j 3 libjpeg.la
    make install-libLTLIBRARIES install-includeHEADERS install-data-local
)
(
    cd djvulibre-3.5.30
    ./configure --prefix="$prefix" --with-jpeg="$prefix" --disable-xmltools --disable-desktopfiles
    grep -q '^#define HAVE_JPEG 1' config.h
    make -C libdjvu -j 3
    make -C libdjvu install
)
