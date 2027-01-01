#!/usr/bin/env bash
set -euo pipefail
source packaging/build.sh
dest="win/DjVu Reader"
mkdir -p "$dest"
strip build/DjVuReader.exe
g++ -Wall -Wextra -Wpedantic -std=c++20 -O2 -s -static -municode -mwindows packaging/update_windows.cpp -lgdi32 -lversion -o "$dest/ReaderUpdate.exe"
cp build/DjVuReader.exe LICENSE "$dest/"
printf '[Paths]\nPrefix=.\nPlugins=plugins\nQmlImports=qml\n' >"$dest/qt.conf"

# Discover the Qt installation from the UCRT64 package database.
qtfile() {
    pacman -Ql "mingw-w64-ucrt-x86_64-qt6-$1" | awk -v suffix="$2" '$2 ~ suffix { print $2 }'
}
platform=$(qtfile base '/platforms/qwindows.dll$')
plugins=${platform%/platforms/*}
quick=$(qtfile declarative '/qml/QtQuick/qmldir$')
qml=${quick%/QtQuick/qmldir}
test -f "$platform" && test -f "$quick" || exit 1
for plugin in platforms/qwindows tls/qschannelbackend sqldrivers/qsqlite imageformats/qjpeg imageformats/qsvg; do
    install -D "$plugins/$plugin.dll" "$dest/plugins/$plugin.dll"
done
mkdir -p "$dest/qml/Qt/labs"
cp -R "$qml/QtQuick" "$qml/QtQml" "$dest/qml/"
cp -R "$qml/Qt/labs/folderlistmodel" "$dest/qml/Qt/labs/"
find "$dest/qml" -type f \( -name '*.qmltypes' -o -name '*.a' \) -delete

# Resolve the complete import graph, including dynamically loaded QML plugins.
declare -A seen
shopt -s nocasematch
bundle() {
    local file=$1 dll
    while IFS= read -r dll; do
        [[ -f /ucrt64/bin/$dll && -z ${seen[${dll,,}]:-} ]] || continue
        seen[${dll,,}]=1
        cp "/ucrt64/bin/$dll" "$dest/"
        bundle "/ucrt64/bin/$dll"
    done < <(objdump -p "$file" | awk '/DLL Name:/ {sub(/\r$/, "", $3); print $3}')
}
while IFS= read -r -d '' binary; do
    bundle "$binary"
done < <(find "$dest" -type f \( -iname '*.dll' -o -iname '*.exe' \) -print0)
cp -R /ucrt64/share/licenses "$dest/licenses"
(cd "$dest" && { find . -type f -print | sed 's|^./||'; printf '%s\n' package-files.txt; } | sort -u >package-files.txt)
(cd win && zip -qr "../release/DjVuReader-$version-Windows-x64.zip" 'DjVu Reader')
(cd "$dest" && find . -depth -mindepth 1 | while IFS= read -r file; do
    action=Delete
    if test -d "$file"; then action=RMDir; fi
    # Leave $INSTDIR literal for NSIS to expand at uninstall time.
    # shellcheck disable=SC2016
    printf '%s "$INSTDIR\\%s"\n' "$action" "${file#./}" | tr / '\134'
done) >files.nsh
cp packaging/windows.nsi install.nsi
"/c/Program Files (x86)/NSIS/makensis.exe" -V2 -INPUTCHARSET UTF8 "-DVERSION=$version" install.nsi

# A separate CI fixture exercises the restart after a successful preflight.
mkdir -p "build/rollback/DjVu Reader/new-plugin/bin"
gcc -Wall -Wextra -Wpedantic -static tests/windows-early-exit.c -o "build/rollback/DjVu Reader/DjVuReader.exe"
touch "build/rollback/DjVu Reader/new-plugin/bin/added-by-update.dll"
printf '%s\n' DjVuReader.exe new-plugin/bin/added-by-update.dll package-files.txt >"build/rollback/DjVu Reader/package-files.txt"
(cd build/rollback && zip -qr "../early-exit.zip" 'DjVu Reader')
"/c/Program Files (x86)/NSIS/makensis.exe" -V2 -INPUTCHARSET UTF8 "-DVERSION=99.0.0" \
    "-DOUTPUT=build\early-exit.exe" "-DPAYLOAD=build\rollback\DjVu Reader" install.nsi
