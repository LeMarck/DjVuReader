#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C.UTF-8
source packaging/build.sh -DREADER_SYSTEM_QML=ON
strip build/DjVuReader
id=org.openreader.djvu
mkdir -p deb/DEBIAN deb/usr/share/{applications,doc/djvureader,icons/hicolor/512x512/apps}
install -Dm755 build/DjVuReader deb/usr/bin/djvureader
sed 's/^Exec=DjVuReader /Exec=djvureader /' "assets/$id.desktop" >"deb/usr/share/applications/$id.desktop"
cp assets/DjVuReader.png "deb/usr/share/icons/hicolor/512x512/apps/$id.png"
cp LICENSE deb/usr/share/doc/djvureader/copyright
cat >deb/DEBIAN/control <<CONTROL
Package: djvureader
Version: $version-1
Architecture: amd64
Section: graphics
Priority: optional
Maintainer: DjVu Reader <build@localhost.invalid>
Depends: libc6 (>= 2.38), libstdc++6 (>= 14), libgcc-s1, libdjvulibre21, libqt6core6t64 (>= 6.8.2), libqt6gui6, qt6-svg-plugins, libqt6network6, ca-certificates, libqt6sql6, libqt6sql6-sqlite, libqt6qml6, libqt6quick6, libqt6quickcontrols2-6, qt6-qpa-plugins, qml6-module-qtquick, qml6-module-qtquick-controls, qml6-module-qtquick-layouts, qml6-module-qtquick-dialogs, qml6-module-qtqml, qml6-module-qtqml-models, qml6-module-qtqml-workerscript, qml6-module-qtquick-templates, qml6-module-qtquick-window, qml6-module-qt-labs-folderlistmodel
Recommends: pkexec, qt6-wayland, fonts-dejavu-core
Description: Desktop DjVu viewer with reading history and automatic session recovery
CONTROL
install -Dm755 packaging/install-deb.sh deb/usr/lib/djvureader/install-deb
debfile="release/djvureader_${version}-1_amd64.deb"
dpkg-deb --root-owner-group --build deb "$debfile"
dpkg-deb -x "$debfile" unpacked
cmp build/DjVuReader unpacked/usr/bin/djvureader
test -x unpacked/usr/lib/djvureader/install-deb
sh -n unpacked/usr/lib/djvureader/install-deb

mkdir AppDir
cp -R deb/usr AppDir/
rm AppDir/usr/lib/djvureader/install-deb
mkdir -p AppDir/usr/share/djvureader
touch AppDir/usr/share/djvureader/appimage
cp "deb/usr/share/applications/$id.desktop" AppDir/
cp assets/DjVuReader.png "AppDir/$id.png"
ln -s "$id.png" AppDir/.DirIcon
qt=/usr/lib/x86_64-linux-gnu/qt6
mkdir -p AppDir/usr/{lib,plugins/platforms,plugins/sqldrivers}
cp -R "$qt/qml" AppDir/usr/
cp "$qt/plugins/platforms/"libq{xcb,offscreen}.so AppDir/usr/plugins/platforms/
cp "$qt/plugins/sqldrivers/libqsqlite.so" AppDir/usr/plugins/sqldrivers/
cp -R "$qt/plugins/xcbglintegrations" "$qt/plugins/imageformats" "$qt/plugins/tls" AppDir/usr/plugins/
test -f AppDir/usr/plugins/imageformats/libqsvg.so
printf '[Paths]\nPrefix=..\nPlugins=plugins\nQmlImports=qml\n' >AppDir/usr/bin/qt.conf
cat >AppDir/AppRun <<'RUN'
#!/bin/sh
root=$(dirname "$(readlink -f "$0")")/usr
export LD_LIBRARY_PATH="$root/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export QT_PLUGIN_PATH="$root/plugins"
export QML_IMPORT_PATH="$root/qml"
# Only these two platforms ship in the AppImage. Use XWayland on Wayland.
if [ "${QT_QPA_PLATFORM:-}" != offscreen ]; then export QT_QPA_PLATFORM=xcb; fi
exec "$root/bin/djvureader" "$@"
RUN
chmod +x AppDir/AppRun
# Resolve dependencies of the program and dynamically loaded Qt modules.
find AppDir/usr -type f \( -name '*.so' -o -name djvureader \) -exec ldd {} + >deps
if grep 'not found' deps; then exit 1; fi
awk '$2=="=>" && $3 ~ /^\// {print $3}' deps | sort -u >libs
while read -r lib; do
    case "${lib##*/}" in
        libc.so.*|libm.so.*|libpthread.so.*|libdl.so.*|librt.so.*|libresolv.so.*|libGL*|libEGL*|libOpenGL*) continue ;;
    esac
    cp -L "$lib" AppDir/usr/lib/
done <libs
# Keep Debian copyright notices for the bundled libraries and QML modules.
for pkg in $(dpkg-query -W -f='${Package}\n' | grep -E '^(lib|qml6-|qt6-)'); do
    notice="/usr/share/doc/$pkg/copyright"
    if [[ -f $notice ]]; then install -Dm644 "$notice" "AppDir/usr/share/doc/$pkg/copyright"; fi
done
# Only the upstream AppImage launcher is prebuilt. Reject unexpected bytes.
curl -fsSL --retry 3 https://github.com/AppImage/type2-runtime/releases/download/continuous/runtime-x86_64 -o runtime
echo '617aa77314d57c8b8e4fae9c3f0b35af7b30d5529cb69e98f64f92510ed98a46  runtime' | sha256sum -c
mksquashfs AppDir app.squash -noappend -comp zstd -all-root -no-progress
out="release/DjVuReader-$version-x86_64.AppImage"
cat runtime app.squash >"$out"
chmod +x "$out"
"$out" --appimage-extract >/dev/null
cmp squashfs-root/usr/bin/djvureader build/DjVuReader
# The CI container has no FUSE, so use the AppImage extraction runtime.
QT_QPA_PLATFORM=offscreen APPIMAGE_EXTRACT_AND_RUN=1 sh src/install.sh appimage "$out" "$PWD/Update Test.AppImage" "$version"
for exe in unpacked/usr/bin/djvureader squashfs-root/AppRun; do
    QT_QPA_PLATFORM=offscreen "$exe" --check-tls
    profile=$(mktemp -d)
    suffix=djvu
    if [[ $exe = squashfs-root/AppRun ]]; then suffix=djv; fi
    sample="$profile/Книга 1.$suffix"
    cp tests/book.djvu "$sample"
    HOME="$profile" QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software "$exe" "$sample" &
    pid=$!
    sleep 4
    kill "$pid"
    wait "$pid" || true
    grep -Fq ".$suffix" "$profile/.local/share/OpenReader/DjVuReader/session.ini"
done

# Exercise the packaged XCB plugins with real OpenGL through Mesa under Xvfb.
for backend in glx egl; do
    test -f "squashfs-root/usr/plugins/xcbglintegrations/libqxcb-$backend-integration.so"
done
env -u QT_QUICK_BACKEND -u QT_QPA_PLATFORM LIBGL_ALWAYS_SOFTWARE=1 \
    xvfb-run -a bash tests/appimage-x11.sh
