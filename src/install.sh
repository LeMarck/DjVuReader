#!/bin/sh
# Staging only. The reader performs the final atomic swap and restarts.
set -eu
kind=$1
package=$2
stage=$3
version=$4
case "$kind" in
    mac)
        mount="$package.volume"
        mkdir "$mount"
        cleanup_volume() {
            /usr/bin/hdiutil detach -quiet "$mount" || true
            rmdir "$mount" 2>/dev/null || true
        }
        trap cleanup_volume EXIT
        /usr/bin/hdiutil attach -nobrowse -readonly -mountpoint "$mount" "$package"
        src="$mount/DjVu Reader.app"
        /usr/bin/codesign --verify --deep --strict "$src"
        plist="$src/Contents/Info.plist"
        test "$(/usr/bin/plutil -extract CFBundleIdentifier raw "$plist")" = org.openreader.djvu
        test "$(/usr/bin/plutil -extract CFBundleShortVersionString raw "$plist")" = "$version"
        /usr/bin/ditto "$src" "$stage"
        "$stage/Contents/MacOS/DjVuReader" --check-tls
        ;;
    appimage)
        cp "$package" "$stage"
        chmod 700 "$stage"
        "$stage" --check-tls
        ;;
    deb)
        # Do not exec the privileged manager in the staging shell.
        /usr/bin/pkexec /usr/lib/djvureader/install-deb "$5" "$version" <"$package"
        test "$(/usr/bin/dpkg-query -W -f='${Version}' djvureader)" = "$version-1"
        /usr/bin/djvureader --check-tls
        ;;
    *) exit 1 ;;
esac
