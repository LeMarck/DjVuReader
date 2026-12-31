#!/usr/bin/env bash
set -euo pipefail
export MACOSX_DEPLOYMENT_TARGET=14.4
bash packaging/macos-deps.sh
source packaging/build.sh -DCMAKE_OSX_ARCHITECTURES=arm64 -DREADER_DEFER_CODESIGN=ON \
    -DCMAKE_OSX_DEPLOYMENT_TARGET="$MACOSX_DEPLOYMENT_TARGET" \
    -DCMAKE_PREFIX_PATH="$PWD/deps/qt;$PWD/deps" \
    -DDJVU_INCLUDE="$PWD/deps/include" -DDJVU_LIB="$PWD/deps/lib/libdjvulibre.dylib"
# macdeployqt scans every SQL driver, including ones requiring external clients.
# Limit the private SDK to SQLite during deployment, then restore it for rebuilds.
(
    drivers=deps/qt/plugins/sqldrivers
    unused=$(mktemp -d "$PWD/deps/unused.XXXXXX")
    trap 'mv "$unused"/*.dylib "$drivers/"; rmdir "$unused"' EXIT
    mv "$drivers"/libqsql{mimer,odbc,psql}.dylib "$unused/"
    cmake --install build --prefix "$PWD/stage"
)
mkdir image
app='image/DjVu Reader.app'
mv stage/DjVuReader.app "$app"
test -f "$app/Contents/PlugIns/imageformats/libqsvg.dylib"
cp LICENSE image/
cp deps/jpeg-9f/README image/JPEG-LICENSE.txt
echo 'This software is based in part on the work of the Independent JPEG Group.' >image/NOTICE.txt
ln -s /Applications image/Applications
binary="$app/Contents/MacOS/DjVuReader"
plutil -replace LSMinimumSystemVersion -string "$MACOSX_DEPLOYMENT_TARGET" "$app/Contents/Info.plist"
python3 packaging/check_macos.py "$app" "$MACOSX_DEPLOYMENT_TARGET" --strip-sdk-rpaths
test "$(plutil -extract CFBundleShortVersionString raw "$app/Contents/Info.plist")" = "$version"
# Qt deploys nested code first. Sign the final bundle locally without a Developer ID.
codesign --force --deep --sign - "$app"
codesign --verify --deep --strict "$app"
plist="$app/Contents/Info.plist"
test "$(plutil -extract CFBundleDocumentTypes.0.CFBundleTypeRole raw "$plist")" = Viewer
for suffix in djvu djv; do
    plutil -extract UTImportedTypeDeclarations.0.UTTypeTagSpecification xml1 -o - "$plist" | grep "<string>$suffix</string>" >/dev/null
done
unset QT_PLUGIN_PATH QML_IMPORT_PATH QML2_IMPORT_PATH
"$binary" --check-tls
profile=$(mktemp -d)
HOME="$profile" CFFIXED_USER_HOME="$profile" DYLD_PRINT_LIBRARIES=1 "$binary" "$PWD/tests/book.djvu" 2>loaded.log &
pid=$!
sleep 6
kill "$pid" || { tail -50 loaded.log; exit 1; }
wait "$pid" || true
grep -q book.djvu "$profile/Library/Application Support/OpenReader/DjVuReader/session.ini"
if grep -F "$PWD/deps/" loaded.log || grep -E '/(opt/homebrew|usr/local/(Cellar|opt))/' loaded.log; then
    echo 'Unexpected host libraries in the deployed application' >&2
    exit 1
fi
out="release/DjVuReader-$version-macOS-arm64.dmg"
hdiutil create -quiet -volname 'DjVu Reader' -srcfolder image -format UDZO "$out"
hdiutil verify -quiet "$out"
# Exercise the exact DMG mount, signature, version and staging path used by the reader.
sh src/install.sh mac "$PWD/$out" "$PWD/stage/Update Test.app" "$version"
