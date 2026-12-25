<p align="center">
  <img src="assets/DjVuReader.png" width="128" height="128" alt="DjVu Reader">
</p>

<h1 align="center">DjVu Reader</h1>

<p align="center"><a href="README.md">Русский</a> · <strong>English</strong></p>

<p align="center">
  <img src="https://img.shields.io/badge/version-1.0.0-197565" alt="Version 1.0.0">
  <img src="https://img.shields.io/badge/desktop-macOS%20%7C%20Windows%20%7C%20Linux-375569" alt="Platforms">
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-GPL--2.0--or--later-555555" alt="GPL 2.0 or later"></a>
</p>

<p align="center"><a href="https://github.com/LeMarck/DjVuReader/releases/latest"><strong>Download the latest release</strong></a></p>

DjVu Reader opens DjVu books and scans and remembers your page, scroll position and zoom level for each document. It works offline. The interface is in Russian.

[Installation](#installation) · [Reading](#reading) · [Controls](#controls) · [Build](#build) · [Tests](#tests) · [Limitations](#limitations)

| Library and reading progress | Book with an embedded outline |
| --- | --- |
| [![Recent books with thumbnails and progress](docs/screenshots/library.png)](docs/screenshots/library.png) | [![Reader with the chapter drawer open](docs/screenshots/reader.png)](docs/screenshots/reader.png) |

## Installation

This repository contains the source code. If you do not have a package, [build the app](#build). The table lists the packages built for version 1.0.0.

| Platform | Getting started | Verification |
| --- | --- | --- |
| macOS, Apple Silicon | Open the DMG and drag DjVu Reader to Applications | Ran on Apple Silicon |
| Windows x64 | Run the EXE installer or extract the entire ZIP and open `DjVuReader.exe` | Both versions ran under Wine |
| Linux x86-64 | Run the AppImage or install the Debian 13 package | Both packages ran in QEMU |
| Android | Experimental source support. No APK available | Build and runtime unverified |

The Windows installer is unsigned. The macOS application has an ad hoc signature and has not been notarized by Apple.

**AppImage** requires glibc 2.39 or later and X11 or XWayland. From the directory containing the file, run

```sh
chmod +x DjVuReader-1.0.0-x86_64.AppImage
./DjVuReader-1.0.0-x86_64.AppImage
```

**Debian 13** can install the package and its dependencies with

```sh
sudo apt install ./djvureader_1.0.0-1_amd64.deb
```

## Reading

1. Click **Открыть** (Open) or drag a file into the library. You can also pass a file path as the first command-line argument.
2. Scroll continuously, enter a page number at the bottom, or drag the slider. The **☰** button opens the outline when the document contains recognized internal page links.
3. **Close the window while reading** to reopen the same book next time. Click **←** before closing to start in the library instead.

Select a recent book to resume reading. **×** removes its history entry and leaves the original file on disk. Switch between light and dark themes in the library.

## Controls

| Action | Key or gesture |
| --- | --- |
| Open a file from the library | `Ctrl+O` or `⌘O` on macOS |
| Scroll up or down | `↑` or `↓` |
| Scroll by almost one screen | `Page Up`, `Page Down` or `Space` to scroll down |
| Go to the first or last page | `Home` or `End` |
| Jump to a page | Type a page number and press `Enter` |
| Zoom from 100% to 400% | **−** and **+**, pinch, or `Ctrl` + mouse wheel on Windows and Linux |
| Reset to fit width | Click the zoom percentage at the top |
| Close the outline or return to the library | `Esc` |

## Build

Use CMake 3.22+, Ninja, a C++20 compiler, Qt 6.5+ and DjVuLibre with development headers. The application uses Qt Quick, QML, Quick Controls, Quick Dialogs, Concurrent and Qt SQL with its SQLite driver. The tests require Qt Test.

Run the commands from the repository root. CMake builds the application and tests. Creating installers and the AppImage requires separate packaging steps.

### macOS

Tested with Qt 6.12.1, DjVuLibre 3.5.30 and Apple Clang 21.

```sh
brew install cmake ninja qtbase qtdeclarative qtsvg djvulibre
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
open build/DjVuReader.app
cmake --install build --prefix "$PWD/dist"
```

### Linux

On Debian 13, install the dependencies and build the application. Package tests used Qt 6.8.2.

```sh
sudo apt install build-essential cmake ninja-build libdjvulibre-dev \
  qt6-base-dev qt6-declarative-dev qt6-qpa-plugins libqt6sql6-sqlite \
  qml6-module-qtqml qml6-module-qtqml-models qml6-module-qtqml-workerscript \
  qml6-module-qtquick qml6-module-qtquick-controls qml6-module-qtquick-dialogs \
  qml6-module-qtquick-layouts qml6-module-qtquick-templates \
  qml6-module-qtquick-window qml6-module-qt-labs-folderlistmodel

cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
./build/DjVuReader
```

[Ubuntu 24.04](https://packages.ubuntu.com/noble/qt6-base-dev) ships Qt 6.4.2, below the minimum required version. Install Qt 6.5+ with the modules listed above and the SQLite driver. Use its `bin/qt-cmake` instead of `cmake` for the configuration step. APT can supply the compiler, Ninja, CMake and `libdjvulibre-dev`.

### Windows

The x64 build used MinGW-w64 and MSYS2 UCRT64 libraries with Qt 6.12.1. For a local build in the UCRT64 shell, use matching packages from the same environment.

```sh
pacman -S --needed mingw-w64-ucrt-x86_64-{gcc,cmake,ninja,qt6-base,qt6-declarative,djvulibre}
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
./build/DjVuReader.exe
```

<details>
<summary>Alternative for MSVC x64</summary>

In a Visual Studio 2022 Developer PowerShell, substitute your local paths for Qt and DjVuLibre built for MSVC. Add the directory containing the DjVuLibre DLL and its dependencies to `PATH`. This configuration is untested.

```powershell
$env:PATH = "C:\Qt\6.8.3\msvc2022_64\bin;C:\djvu\bin;$env:PATH"
qt-cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DDJVU_INCLUDE=C:/djvu/include -DDJVU_LIB=C:/djvu/lib/libdjvulibre.lib
cmake --build build
ctest --test-dir build --output-on-failure
cmake --install build --prefix dist
```

</details>

### Android

The experimental arm64-v8a configuration requires a JDK, Android SDK, compatible NDK and matching desktop and Android Qt versions. Set `QT_HOST` and `QT_ANDROID` to the Qt installation directories. Set `DJVU_ANDROID` to the prefix containing DjVuLibre headers and the library for your ABI. Set the SDK and NDK paths. The example assumes that all dependencies of `libdjvulibre.so` are available on the device or built into the library.

```sh
"$QT_ANDROID/bin/qt-cmake" -S . -B build-android -G Ninja \
  -DQT_HOST_PATH="$QT_HOST" -DANDROID_ABI=arm64-v8a \
  -DANDROID_SDK_ROOT="$ANDROID_SDK_ROOT" -DANDROID_NDK_ROOT="$ANDROID_NDK_ROOT" \
  -DDJVU_INCLUDE="$DJVU_ANDROID/include" -DDJVU_LIB="$DJVU_ANDROID/lib/libdjvulibre.so" \
  -DBUILD_TESTING=OFF
cmake --build build-android --target apk
```

## Tests

```sh
ctest --test-dir build --output-on-failure
```

- [reader](tests/test.cpp) checks rendering, numeric and named outline links, reading history, session recovery, missing files and corrupt documents.
- [interface](tests/ui.cpp) simulates drag and drop, outline navigation and reopening a recent book. It also checks a narrow window and a book without an outline. Set `READER_SCREENSHOTS=1` before running CTest to save screenshots.

Both suites passed on macOS, under Wine and in QEMU. UI tests used Qt software rendering offscreen.

## Limitations

- The application data directory contains the history in `books.sqlite` and session settings in `session.ini`. Reopen a moved file at its new path. A crash can lose the most recent position changes.
- On Android, the app copies `content://` documents into private storage. Reimport a file to see changes to the original. Removing its history entry leaves the copy in place. Bundle multi-file documents into one DjVu file before importing.

### Further testing

Native Windows and Linux sessions, system file pickers, touch gestures and Android session recovery still need testing.

## License

The application code is licensed under [GPL-2.0-or-later](LICENSE). Qt and DjVuLibre have their own licenses.
