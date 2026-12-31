# DjVu Reader · Сборка

[README](../README.md) · [English](BUILDING.en.md)

Нужны CMake 3.22+, Ninja, компилятор C++20, Qt 6.5+ и DjVuLibre с заголовками. Приложение использует Qt Quick, QML, Quick Controls, Quick Dialogs, Qt Network, Concurrent и Qt SQL с драйвером SQLite. Для тестов нужен Qt Test. На macOS для системного меню Dock нужен Qt Widgets из qtbase.

Выполняйте команды из корня проекта. CMake собирает программу и тесты. Создание установщиков и AppImage требует отдельной упаковки.

### macOS

Для сборки DMG с целевой версией macOS 14.4 установите Xcode, CMake и Ninja и выполните `bash packaging/macos.sh` на Mac с Apple Silicon. Скрипт проверяет минимальную версию macOS для каждого бинарного файла в пакете. При локальной разработке с Homebrew зависимости могут требовать более новую систему.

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

Для Debian 13 установите зависимости и соберите приложение. Для проверки пакетов использовалась Qt 6.8.2.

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

В [Ubuntu 24.04](https://packages.ubuntu.com/noble/qt6-base-dev) системная Qt 6.4.2 ниже требуемой версии. Установите Qt 6.5+ с перечисленными выше модулями и драйвером SQLite. Для конфигурации используйте `bin/qt-cmake` из этой установки вместо `cmake`. Компилятор, Ninja, CMake и `libdjvulibre-dev` можно установить через APT.

### Windows

Для сборки x64 использовались MinGW-w64 и библиотеки MSYS2 UCRT64 с Qt 6.12.1. Для локальной сборки в терминале UCRT64 используйте совместимые пакеты из одного окружения.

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
