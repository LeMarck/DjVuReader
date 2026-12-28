<p align="center">
  <img src="assets/DjVuReader.png" width="128" height="128" alt="DjVu Reader">
</p>

<h1 align="center">DjVu Reader</h1>

<p align="center"><a href="README.md">Русский</a> · <strong>English</strong></p>

<p align="center">
  <img src="https://img.shields.io/badge/version-1.1.3-197565" alt="Version 1.1.3">
  <img src="https://img.shields.io/badge/desktop-macOS%20%7C%20Windows%20%7C%20Linux-375569" alt="Platforms">
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-GPL--2.0--or--later-555555" alt="GPL 2.0 or later"></a>
</p>

<p align="center"><a href="https://github.com/LeMarck/DjVuReader/releases/latest"><strong>Download the latest release</strong></a></p>

DjVu Reader opens DjVu books and scans and remembers your page, scroll position and zoom level for each document. It works offline. The interface is in Russian.

[Installation](#installation) · [Reading](#reading) · [Controls](#controls) · [Build](#build) · [Tests](#tests) · [Limitations](#limitations)

| Library and reading progress | Book with an embedded outline |
| --- | --- |
| [![Recent books with thumbnails and progress](docs/screenshots/library.png)](docs/screenshots/library.png) | [![Reader with the chapter drawer open](docs/screenshots/reader.png)](docs/screenshots/reader.png) |
| [![Night theme](docs/screenshots/dark.png)](docs/screenshots/dark.png) | [![Reading settings](docs/screenshots/settings.png)](docs/screenshots/settings.png) |

[Code signing policy](CODE_SIGNING.md) · [Privacy](PRIVACY.md) · [Security](SECURITY.md) · [Release process](RELEASING.md)

## Installation

This repository contains the source code. If you do not have a package, [build the app](#build). The table lists the packages built for version 1.1.3.

| Platform | Getting started | Verification |
| --- | --- | --- |
| macOS 14.4+, Apple Silicon | Open the DMG and drag DjVu Reader to Applications | Ran on Apple Silicon |
| Windows x64 | Run the EXE installer or extract the entire ZIP and open `DjVuReader.exe` | Build and tests · Windows x64 |
| Linux x86-64 | Run the AppImage or install the Debian 13 package | Build and tests · Debian 13 amd64 |

The Windows installer is unsigned. The macOS application has an ad hoc signature and has not been notarized by Apple.

### First launch

Use [GitHub Releases](https://github.com/LeMarck/DjVuReader/releases/latest) and adjust the example version below to match your download. If the OS warns about an unknown publisher, [verify the checksum and provenance](CODE_SIGNING.md). Stop if they do not match.

- **macOS**. Launch the app from Applications. If macOS cannot verify the developer, follow [Apple’s guidance](https://support.apple.com/102445) after verification. Keep Gatekeeper enabled.
- **Windows**. Run the installer or extract the entire ZIP to a new folder. Keep the DLLs and subfolders next to the executable. SmartScreen may show a warning. Keep system protections enabled.
- **Linux**. Use the DEB on Debian 13 or give the AppImage execute permission as shown below.

Choose **Открыть файл** (Open file) to read a local DjVu book. No internet connection is required.

**AppImage** requires glibc 2.39 or later and X11 or XWayland. From the directory containing the file, run

```sh
chmod +x DjVuReader-1.1.3-x86_64.AppImage
./DjVuReader-1.1.3-x86_64.AppImage
```

**Debian 13** can install the package and its dependencies with

```sh
sudo apt install ./djvureader_1.1.3-1_amd64.deb
```

## Updates

Click the down arrow next to the library theme button to [check for updates](docs/screenshots/updates.png) on GitHub. Startup checks are optional and off by default. Reading works offline.

Choose **Скачать и установить** (download and install) or **Позже** (later). Close other copies first. The reader downloads the package into a temporary directory, checks its size and SHA-256 against GitHub release metadata, installs it and restarts. You can cancel during the download. Approve system prompts if required.

The updater replaces a writable macOS app from its DMG, runs the Windows installer or extracts the portable ZIP with system tar.exe, replaces a writable AppImage, or uses APT and polkit on Debian 13. Keep portable installations in a dedicated directory. Use **Скачать в браузере** for manual installation. If automatic installation is unavailable or fails, use the package or release page link. See [package verification](CODE_SIGNING.md). Install 1.1.3 manually when upgrading from 1.1.2 or earlier.

## Reading

1. Click **Открыть файл** (Open) or drag a file into the library. You can also pass a file path as the first command-line argument.
2. Scroll continuously, enter a page number at the bottom, or drag the slider. The **Содержание** button opens the outline when the document contains recognized internal page links.
3. **Close the window while reading** to reopen the same book next time. Click **←** before closing to start in the library instead.

Select a recent book to resume reading. **×** removes its history entry and leaves the original file on disk. In 1.1.0, search recent titles with `Ctrl+F` or `⌘F` on Mac.

### Reading preferences in 1.1.0

Open **Настройки чтения** (reading settings) at the top right of the reader.

- Select continuous scrolling, single pages or two-page spreads. Press `←` or `→` to navigate. In paged modes you can also use the bottom arrows or swipe horizontally at 100% zoom.
- Choose Light, Night or Sepia in the library or reader. The theme applies across the app and persists after restarting. Brightness and contrast are saved per book. Rotation applies to the whole book. Automatic cropping reduces light margins while preserving page proportions.
- Select **Лупа ×2** and move the pointer or your finger over the page. Auto-scroll moves through the document or turns pages at the chosen speed.
- Click **Полный экран** (Full screen) on the top toolbar or press `F11`. Tap the page to reveal the controls. Press `F11` again to exit.

Page settings and scrolling speed are saved per book. The magnifier and auto-scroll start disabled. Removing a book from history clears its settings. The original file stays unchanged.

## Controls

| Action | Key or gesture |
| --- | --- |
| Open a file from the library | `Ctrl+O` or `⌘O` on macOS |
| Scroll up or down | `↑` or `↓` |
| Scroll by almost one screen | `Page Up`, `Page Down` or `Space` to scroll down |
| Go to the first or last page | `Home` or `End` |
| Jump to a page | Type a page number and press `Enter` |
| Zoom from 100% to 400% | **−** and **+**, pinch, or `Ctrl` + mouse wheel on Windows and Linux |
| Fit width or page | Click the zoom percentage at the top |
| Dismiss a panel, stop a tool, leave full screen or return to the library | `Esc` |

## Build

Use CMake 3.22+, Ninja, a C++20 compiler, Qt 6.5+ and DjVuLibre with development headers. The application uses Qt Quick, QML, Quick Controls, Quick Dialogs, Qt Network, Concurrent and Qt SQL with its SQLite driver. The tests require Qt Test.

Run the commands from the repository root. CMake builds the application and tests. Creating installers and the AppImage requires separate packaging steps.

### macOS

To build a DMG targeting macOS 14.4, install Xcode, CMake and Ninja and run `bash packaging/macos.sh` on Apple Silicon. The script checks the minimum macOS version of every bundled binary. Homebrew dependencies for local development may require a newer system.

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

## Tests

```sh
ctest --test-dir build --output-on-failure
```

- [updates](tests/updates.cpp) covers version checks, package selection and network errors without contacting GitHub.
- [reader](tests/test.cpp) checks rendering, numeric and named outline links, reading history, session recovery, missing files and corrupt documents.
- [interface](tests/ui.cpp) simulates drag and drop, outline navigation and reopening a recent book. It also checks a narrow window and a book without an outline. Set `READER_SCREENSHOTS=1` before running CTest to save screenshots.

Both suites passed on macOS, Windows and Linux with the Qt software renderer and offscreen UI tests.

## Limitations

- The application data directory contains the history in `books.sqlite` and session settings in `session.ini`. Reopen a moved file at its new path. A crash can lose the most recent position changes.

### Further testing

Native file pickers and trackpad gestures.

## License

The application code is licensed under [GPL-2.0-or-later](LICENSE). Qt and DjVuLibre have their own licenses.
