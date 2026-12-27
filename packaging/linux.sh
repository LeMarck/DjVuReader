#!/usr/bin/env bash
set -euo pipefail
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build -j 3
ctest --test-dir build --output-on-failure
mkdir -p release
# Retain the verified 1.0.0 runtime, desktop integration and license files.
url=https://github.com/LeMarck/DjVuReader/releases/download/v1.0.0
curl -fsSL --retry 3 "$url/DjVuReader-1.0.0-x86_64.AppImage" -o base.AppImage
curl -fsSL --retry 3 "$url/djvureader_1.0.0-1_amd64.deb" -o base.deb
echo '61983cc1f35fbc70063f8c53ccda7a3920236d7df7206c84011717b5d0ae1421  base.AppImage' | sha256sum -c
echo '2e863137188e1332181b131d89ea75eeeacd00ab71ae666508282eebc6d1e74b  base.deb' | sha256sum -c
strip build/DjVuReader
dpkg-deb -R base.deb deb
sed -i 's/^Version: .*/Version: 1.1.0-1/' deb/DEBIAN/control
install -m755 build/DjVuReader deb/usr/bin/djvureader
rm -f deb/DEBIAN/md5sums
dpkg-deb --root-owner-group --build deb release/djvureader_1.1.0-1_amd64.deb
offset=944632
unsquashfs -offset "$offset" -d AppDir base.AppImage
exe=$(find AppDir -type f -iname djvureader -print -quit)
test -n "$exe"
install -m755 build/DjVuReader "$exe"
mksquashfs AppDir app.squash -noappend -comp zstd -all-root
out=release/DjVuReader-1.1.0-x86_64.AppImage
head -c "$offset" base.AppImage > "$out"
cat app.squash >> "$out"
chmod +x "$out"
"$out" --appimage-extract >/dev/null
cmp "squashfs-root/${exe#AppDir/}" build/DjVuReader
