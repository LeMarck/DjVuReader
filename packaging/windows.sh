#!/usr/bin/env bash
set -euo pipefail
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build -j 3
ctest --test-dir build --output-on-failure
mkdir -p release
# Use the prior package as a file manifest, replacing the executable and Qt files.
curl -fsSL --retry 3 https://github.com/LeMarck/DjVuReader/releases/download/v1.0.0/DjVuReader-1.0.0-Windows-x64.zip -o base.zip
echo '7db3d086fdeb79446198aef0b3d58edd1d20298647e54e24483ae10e8362ab1b  base.zip' | sha256sum -c
unzip -q base.zip -d win
dest="win/DjVu Reader"
strip build/DjVuReader.exe
cp build/DjVuReader.exe "$dest/"
for dll in "$dest"/*.dll; do
    src="/ucrt64/bin/${dll##*/}"
    if test -f "$src"; then cp "$src" "$dll"; fi
done
for dir in plugins qml; do
    while IFS= read -r -d '' file; do
        rel=${file#"$dest/"}
        for prefix in /ucrt64/share/qt6 /ucrt64/lib/qt6 /ucrt64/share/qt /ucrt64/lib/qt; do
            if test -f "$prefix/$rel"; then cp "$prefix/$rel" "$file"; break; fi
        done
    done < <(find "$dest/$dir" -type f -print0)
done
# Include new transitive DLLs from the current MSYS2 packages.
while read -r file; do
    if test -f "$file"; then cp "$file" "$dest/"; fi
done < <(ldd build/DjVuReader.exe | awk '$3 ~ /^\/ucrt64\/bin\// {print $3}')
(cd win && zip -qr ../release/DjVuReader-1.1.0-Windows-x64.zip 'DjVu Reader')
(cd "$dest" && find . -depth -mindepth 1 | while IFS= read -r file; do
    action=Delete
    if test -d "$file"; then action=RMDir; fi
    printf '%s "$INSTDIR\\%s"\n' "$action" "${file#./}" | tr / '\\'
done) >files.nsh
cp packaging/windows.nsi install.nsi
"/c/Program Files (x86)/NSIS/makensis.exe" -V2 install.nsi
