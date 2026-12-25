<p align="center">
  <img src="assets/DjVuReader.png" width="128" height="128" alt="DjVu Reader">
</p>

<h1 align="center">DjVu Reader</h1>

<p align="center"><strong>Русский</strong> · <a href="README.en.md">English</a></p>

<p align="center">
  <img src="https://img.shields.io/badge/version-1.0.0-197565" alt="Версия 1.0.0">
  <img src="https://img.shields.io/badge/desktop-macOS%20%7C%20Windows%20%7C%20Linux-375569" alt="Платформы">
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-GPL--2.0--or--later-555555" alt="Лицензия GPL 2.0 или новее"></a>
</p>

<p align="center"><a href="https://github.com/LeMarck/DjVuReader/releases/latest"><strong>Скачать последнюю версию</strong></a></p>

DjVu Reader открывает книги и сканы в формате DjVu и запоминает, где вы остановились. Для каждой книги сохраняются страница, положение внутри неё и масштаб. Приложение работает локально, интерфейс на русском языке.

[Установка](#установка) · [Чтение](#чтение) · [Управление](#управление) · [Сборка](#сборка) · [Тесты](#тесты) · [Ограничения](#ограничения)

| Библиотека и прогресс чтения | Книга со встроенным оглавлением |
| --- | --- |
| [![Недавние книги с обложками и прогрессом](docs/screenshots/library.png)](docs/screenshots/library.png) | [![Открытая книга с панелью разделов](docs/screenshots/reader.png)](docs/screenshots/reader.png) |

## Установка

В репозитории хранятся исходники. Если у вас нет готового пакета, перейдите к [сборке](#сборка). В таблице перечислены подготовленные пакеты версии 1.0.0.

| Платформа | Как запустить | Где проверено |
| --- | --- | --- |
| macOS, Apple Silicon | Откройте DMG и перетащите DjVu Reader в «Программы» | На Mac с Apple Silicon |
| Windows x64 | Запустите установщик EXE или распакуйте весь ZIP и откройте `DjVuReader.exe` | Обе версии запущены через Wine |
| Linux x86-64 | Запустите AppImage или установите DEB для Debian 13 | Оба пакета проверены в QEMU |
| Android | Экспериментальная поддержка в исходниках. Готового APK нет | Сборка и запуск не проверены |

Установщик Windows без цифровой подписи. Приложение для macOS подписано локально и не проходило нотариальную проверку Apple.

**AppImage** требует glibc 2.39 или новее и X11 либо XWayland. В каталоге с файлом выполните

```sh
chmod +x DjVuReader-1.0.0-x86_64.AppImage
./DjVuReader-1.0.0-x86_64.AppImage
```

**Debian 13** установит зависимости из репозиториев при выполнении команды

```sh
sudo apt install ./djvureader_1.0.0-1_amd64.deb
```

## Чтение

1. Нажмите **Открыть** или перетащите файл в библиотеку. Можно также передать путь к книге первым аргументом командной строки.
2. Прокручивайте страницы непрерывно. Чтобы перейти к нужному месту, нажмите **☰**, введите номер страницы внизу или переместите ползунок. Кнопка **☰** появляется, когда встроенное оглавление содержит распознанные ссылки на страницы.
3. Чтобы продолжить с того же места при следующем запуске, **закройте окно с открытой книгой**. Если сначала нажать **←**, при следующем запуске откроется библиотека.

Выберите книгу в списке недавних, чтобы восстановить позицию. Кнопка **×** убирает запись из истории, исходный файл остаётся на диске. Светлая и тёмная темы переключаются в библиотеке.

## Управление

| Действие | Клавиши или жест |
| --- | --- |
| Открыть файл из библиотеки | `Ctrl+O` или `⌘O` на Mac |
| Прокрутить текст | `↑` и `↓` |
| Прокрутить почти на высоту окна | `Page Up`, `Page Down` или `Пробел` для прокрутки вниз |
| Перейти на первую или последнюю страницу | `Home` или `End` |
| Перейти по номеру | Введите номер страницы и нажмите `Enter` |
| Изменить масштаб от 100 до 400 % | **−** и **+**, жест двумя пальцами или `Ctrl` + колесо мыши на Windows и Linux |
| Вернуть масштаб по ширине | Нажмите на процент масштаба вверху |
| Закрыть оглавление или вернуться в библиотеку | `Esc` |

## Сборка

Нужны CMake 3.22+, Ninja, компилятор C++20, Qt 6.5+ и DjVuLibre с заголовками. Приложение использует Qt Quick, QML, Quick Controls, Quick Dialogs, Concurrent и Qt SQL с драйвером SQLite. Для тестов нужен Qt Test.

Выполняйте команды из корня проекта. CMake собирает программу и тесты. Создание установщиков и AppImage требует отдельной упаковки.

### macOS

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

В [Ubuntu 24.04](https://packages.ubuntu.com/noble/qt6-base-dev) системная Qt 6.4.2 ниже требуемой версии. Установите Qt 6.5+ с перечисленными выше модулями и драйвером SQLite. Для конфигурации используйте `bin/qt-cmake` из этой установки вместо `cmake`. Компилятор, Ninja, CMake и `libdjvulibre-dev` можно установить через APT.

### Windows

Для сборки x64 использовались MinGW-w64 и библиотеки MSYS2 UCRT64 с Qt 6.12.1. Для локальной сборки в терминале UCRT64 используйте совместимые пакеты из одного окружения.

```sh
pacman -S --needed mingw-w64-ucrt-x86_64-{gcc,cmake,ninja,qt6-base,qt6-declarative,djvulibre}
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

### Android

Экспериментальная конфигурация для arm64-v8a требует JDK, Android SDK, совместимого NDK и одинаковых версий Qt для компьютера и Android. Укажите каталоги Qt в `QT_HOST` и `QT_ANDROID`, а путь к заголовкам и библиотеке DjVuLibre для выбранной ABI в `DJVU_ANDROID`. Задайте пути к SDK и NDK. Пример предполагает, что все зависимости `libdjvulibre.so` доступны на устройстве или включены в библиотеку.

```sh
"$QT_ANDROID/bin/qt-cmake" -S . -B build-android -G Ninja \
  -DQT_HOST_PATH="$QT_HOST" -DANDROID_ABI=arm64-v8a \
  -DANDROID_SDK_ROOT="$ANDROID_SDK_ROOT" -DANDROID_NDK_ROOT="$ANDROID_NDK_ROOT" \
  -DDJVU_INCLUDE="$DJVU_ANDROID/include" -DDJVU_LIB="$DJVU_ANDROID/lib/libdjvulibre.so" \
  -DBUILD_TESTING=OFF
cmake --build build-android --target apk
```

## Тесты

```sh
ctest --test-dir build --output-on-failure
```

- [reader](tests/test.cpp) проверяет рендеринг, оглавление с числовыми и именованными ссылками, историю, возобновление чтения, отсутствующие и повреждённые файлы.
- [interface](tests/ui.cpp) имитирует перетаскивание, переход по оглавлению и повторное открытие из истории. Проверяет узкое окно и книгу без оглавления. Для сохранения снимков задайте `READER_SCREENSHOTS=1` перед запуском CTest.

Оба набора прошли на macOS, в Wine и в QEMU. Тесты интерфейса выполнялись без вывода окна на экран, с программной отрисовкой Qt.

## Ограничения

- История хранится в `books.sqlite`, настройки сеанса в `session.ini` в каталоге данных приложения. После перемещения файла откройте его по новому пути. При аварийном завершении последние изменения позиции могут потеряться.
- На Android файлы из `content://` копируются в закрытый каталог приложения. Изменения оригинала видны после повторного импорта. Удаление из истории оставляет локальную копию. Составные документы лучше заранее объединить в один файл.

### Что ещё предстоит проверить

Запуск на Windows и Linux вне эмуляции, системный диалог выбора файлов, сенсорные жесты и восстановление сеанса на Android.

## Лицензия

Код приложения распространяется по [GPL-2.0-or-later](LICENSE). У Qt и DjVuLibre собственные лицензии.
