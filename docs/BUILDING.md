# DjVu Reader · Сборка

[README](../README.md) · [English](BUILDING.en.md)

Нужны CMake 3.22+, Ninja, компилятор C++20, Qt 6.5+ и DjVuLibre с заголовочными файлами. Приложение использует Qt Quick, QML, Quick Controls, Quick Dialogs, Qt Network, Qt Concurrent и Qt SQL с драйвером SQLite. Для тестов нужен Qt Test, для меню Dock на macOS — Qt Widgets из qtbase.

Запускайте команды из корня проекта. CMake собирает приложение и тесты. Установщики и AppImage [собираются отдельно](../RELEASING.md#локальная-сборка).

### macOS

Для DMG под macOS 14.4 установите Xcode, CMake и Ninja на Mac с Apple Silicon и выполните `bash packaging/macos.sh`. Скрипт проверяет минимальную версию macOS для каждого бинарного файла в пакете. Зависимости из Homebrew для локальной сборки могут требовать более новую версию macOS.

Проверено с Qt 6.12.1, DjVuLibre 3.5.30 и Apple Clang 21.

```sh
brew install cmake ninja qtbase qtdeclarative qtsvg djvulibre
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
open build/DjVuReader.app
cmake --install build --prefix "$PWD/dist"
```

### Linux

Пакеты для Debian 13 проверены с Qt 6.8.2.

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

В [Ubuntu 24.04](https://packages.ubuntu.com/noble/qt6-base-dev) доступна Qt 6.4.2. Установите Qt 6.5+ с указанными выше модулями и драйвером SQLite. При конфигурации замените `cmake` на `bin/qt-cmake` из этой установки. Компилятор, Ninja, CMake и `libdjvulibre-dev` доступны через APT.

### Windows

Сборка x64 проверена с MinGW-w64 и Qt 6.12.1 в MSYS2 UCRT64. Запускайте команды в терминале UCRT64 и устанавливайте пакеты из этого окружения.

```sh
pacman -S --needed mingw-w64-ucrt-x86_64-{gcc,cmake,ninja,qt6-base,qt6-declarative,qt6-svg,djvulibre}
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
./build/DjVuReader.exe
```

<details>
<summary>Альтернатива для MSVC x64</summary>

В Developer PowerShell для Visual Studio 2022 укажите свои пути к Qt и DjVuLibre, собранным для MSVC. Добавьте каталог с DLL DjVuLibre и её зависимостями в `PATH`. Этот вариант не проверялся.

```powershell
$env:PATH = "C:\Qt\6.8.3\msvc2022_64\bin;C:\djvu\bin;$env:PATH"
qt-cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DDJVU_INCLUDE=C:/djvu/include -DDJVU_LIB=C:/djvu/lib/libdjvulibre.lib
cmake --build build
ctest --test-dir build --output-on-failure
cmake --install build --prefix dist
```

</details>
