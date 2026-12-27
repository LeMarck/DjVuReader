#!/usr/bin/env bash
set -euo pipefail

check_window() (
    profile=$(mktemp -d)
    echo "Checking AppImage with QT_QPA_PLATFORM=${QT_QPA_PLATFORM:-unset}"
    HOME="$profile" QT_DEBUG_PLUGINS=1 QSG_INFO=1 squashfs-root/AppRun "$PWD/tests/book.djvu" 2>"$profile/qt.log" &
    pid=$!
    trap 'kill "$pid" 2>/dev/null || true; wait "$pid" || true' EXIT
    for _ in {1..60}; do
        kill -0 "$pid" 2>/dev/null || break
        if grep -q book.djvu "$profile/.local/share/OpenReader/DjVuReader/session.ini" 2>/dev/null &&
            grep -E 'squashfs-root/usr/plugins/xcbglintegrations/libqxcb-(glx|egl)-integration\.so.*loaded library' "$profile/qt.log"; then
            xwininfo -root -tree | grep -iE 'djvu ?reader|book[.]djvu' && return 0
        fi
        sleep 0.25
    done
    xwininfo -root -tree
    grep -i xcbglintegrations "/proc/$pid/maps" || true
    grep -Ei 'xcb|opengl|scenegraph|error|failed' "$profile/qt.log" | tail -40
    echo "No book window with bundled XCB OpenGL integration" >&2
    return 1
)

check_window
export QT_QPA_PLATFORM=wayland
check_window
