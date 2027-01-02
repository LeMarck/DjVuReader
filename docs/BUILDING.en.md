# DjVu Reader · Build

[README](../README.en.md) · [Русский](BUILDING.md)

Use CMake 3.22+, Ninja, a C++20 compiler, Qt 6.5+ and DjVuLibre with development headers. The app uses Qt Quick, QML, Quick Controls, Quick Dialogs, Qt Network, Qt Concurrent and Qt SQL with the SQLite driver. Tests require Qt Test. The macOS Dock menu requires Qt Widgets from qtbase.

Run commands from the repository root. CMake builds the app and tests. [Package installers and AppImage separately](../RELEASING.md#локальная-сборка).

### macOS

To build a DMG for macOS 14.4, install Xcode, CMake and Ninja on an Apple Silicon Mac and run `bash packaging/macos.sh`. The script checks the minimum macOS version of every bundled binary. Homebrew dependencies for local builds may require a newer macOS version.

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

Debian 13 packages were tested with Qt 6.8.2.

```sh
sudo apt install build-essential cmake ninja-build libdjvulibre-dev \
  qt6-base-dev qt6-declarative-dev qt6-qpa-plugins qt6-svg-plugins libqt6sql6-sqlite \
  qml6-module-qtqml qml6-module-qtqml-models qml6-module-qtqml-workerscript \
  qml6-module-qtquick qml6-module-qtquick-controls qml6-module-qtquick-dialogs \
  qml6-module-qtquick-layouts qml6-module-qtquick-templates \
  qml6-module-qtquick-window qml6-module-qt-labs-folderlistmodel

cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
./build/DjVuReader
```

[Ubuntu 24.04](https://packages.ubuntu.com/noble/qt6-base-dev) ships Qt 6.4.2. Install Qt 6.5+ with the modules listed above and the SQLite driver. For the configuration step, replace `cmake` with that installation’s `bin/qt-cmake`. APT provides the compiler, Ninja, CMake and `libdjvulibre-dev`.

### Windows

The x64 build was tested with MinGW-w64 and Qt 6.12.1 in MSYS2 UCRT64. Run these commands in the UCRT64 shell using packages from that environment.

```sh
pacman -S --needed mingw-w64-ucrt-x86_64-{gcc,cmake,ninja,qt6-base,qt6-declarative,qt6-svg,djvulibre}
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
