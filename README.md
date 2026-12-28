<p align="center">
  <img src="assets/DjVuReader.png" width="128" height="128" alt="DjVu Reader">
</p>

<h1 align="center">DjVu Reader</h1>

<p align="center"><strong>Русский</strong> · <a href="README.en.md">English</a></p>

<p align="center">
  <img src="https://img.shields.io/badge/version-1.1.2-197565" alt="Версия 1.1.2">
  <img src="https://img.shields.io/badge/desktop-macOS%20%7C%20Windows%20%7C%20Linux-375569" alt="Платформы">
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-GPL--2.0--or--later-555555" alt="Лицензия GPL 2.0 или новее"></a>
</p>

<p align="center"><a href="https://github.com/LeMarck/DjVuReader/releases/latest"><strong>Скачать последнюю версию</strong></a></p>

DjVu Reader открывает книги и сканы в формате DjVu и запоминает, где вы остановились. Для каждой книги сохраняются страница, положение внутри неё и масштаб. Приложение работает локально, интерфейс на русском языке.

[Установка](#установка) · [Чтение](#чтение) · [Управление](#управление) · [Сборка](#сборка) · [Тесты](#тесты) · [Ограничения](#ограничения)

| Библиотека и прогресс чтения | Книга со встроенным оглавлением |
| --- | --- |
| [![Недавние книги с обложками и прогрессом](docs/screenshots/library.png)](docs/screenshots/library.png) | [![Открытая книга с панелью разделов](docs/screenshots/reader.png)](docs/screenshots/reader.png) |
| [![Ночная тема](docs/screenshots/dark.png)](docs/screenshots/dark.png) | [![Настройки чтения](docs/screenshots/settings.png)](docs/screenshots/settings.png) |

[Code signing policy](CODE_SIGNING.md) · [Конфиденциальность](PRIVACY.md) · [Безопасность](SECURITY.md) · [Выпуск версий](RELEASING.md)

## Установка

В репозитории хранятся исходники. Если у вас нет готового пакета, перейдите к [сборке](#сборка). В таблице перечислены подготовленные пакеты версии 1.1.2.

| Платформа | Как запустить | Где проверено |
| --- | --- | --- |
| macOS 14.4+, Apple Silicon | Откройте DMG и перетащите DjVu Reader в «Программы» | На Mac с Apple Silicon |
| Windows x64 | Запустите установщик EXE или распакуйте весь ZIP и откройте `DjVuReader.exe` | Сборка и тесты · Windows x64 |
| Linux x86-64 | Запустите AppImage или установите DEB для Debian 13 | Сборка и тесты · Debian 13 amd64 |

Установщик Windows без цифровой подписи. Приложение для macOS подписано локально и не проходило нотариальную проверку Apple.

### Первый запуск

Скачайте подходящий файл из [GitHub Releases](https://github.com/LeMarck/DjVuReader/releases/latest). Для другой версии замените номер в командах ниже. Если система предупреждает о неизвестном издателе, сверьте [контрольную сумму и происхождение файла](CODE_SIGNING.md). При расхождении остановите установку.

- **macOS**. Запустите приложение из «Программ». Если macOS не может подтвердить разработчика, после проверки файла используйте [инструкцию Apple](https://support.apple.com/102445). Не отключайте Gatekeeper.
- **Windows**. Запустите установщик или распакуйте ZIP в отдельную папку, сохранив DLL и подпапки рядом с EXE. SmartScreen может показать предупреждение. Не отключайте защиту системы.
- **Linux**. Для Debian 13 удобнее DEB. При использовании AppImage разрешите запуск файла, как показано ниже.

После запуска нажмите **Открыть файл** и выберите книгу DjVu. Интернет для чтения не нужен.

**AppImage** требует glibc 2.39 или новее и X11 либо XWayland. В каталоге с файлом выполните

```sh
chmod +x DjVuReader-1.1.2-x86_64.AppImage
./DjVuReader-1.1.2-x86_64.AppImage
```

**Debian 13** установит зависимости из репозиториев при выполнении команды

```sh
sudo apt install ./djvureader_1.1.2-1_amd64.deb
```

## Чтение

1. Нажмите **Открыть файл** или перетащите файл в библиотеку. Можно также передать путь к книге первым аргументом командной строки.
2. Прокручивайте страницы непрерывно. Чтобы перейти к нужному месту, нажмите **Содержание**, введите номер страницы внизу или переместите ползунок. Кнопка **Содержание** появляется, когда встроенное оглавление содержит распознанные ссылки на страницы.
3. Чтобы продолжить с того же места при следующем запуске, **закройте окно с открытой книгой**. Если сначала нажать **←**, при следующем запуске откроется библиотека.

Выберите книгу в списке недавних, чтобы восстановить позицию. Кнопка **×** убирает запись из истории, исходный файл остаётся на диске. В версии 1.1.0 для поиска по названиям используйте поле вверху или нажмите `Ctrl+F` (`⌘F` на Mac).

### Комфортное чтение в 1.1.0

Откройте **Настройки чтения** в правом верхнем углу книги.

- Выберите **Лента**, **Страница** или **Разворот**. Листайте клавишами `←` и `→`. В двух последних режимах также работают кнопки внизу и горизонтальный свайп при масштабе 100 %.
- Выберите тему **Светлая**, **Ночь** или **Сепия** в библиотеке или в читалке. Тема действует на всё приложение и сохраняется после перезапуска. Яркость и контраст настраиваются отдельно для каждой книги. Поворот применяется ко всей книге. **Убрать поля** сокращает светлые поля каждой страницы с сохранением пропорций.
- Нажмите **Лупа ×2** и ведите указателем или пальцем по странице. **Автопрокрутка** движется по ленте или перелистывает страницы с заданной скоростью.
- Нажмите **Полный экран** на верхней панели или клавишу `F11`. Нажмите на страницу, чтобы показать панели. Для выхода снова нажмите `F11`.

Параметры страницы и скорость сохраняются для каждой книги. Лупу и автопрокрутку нужно включать заново. Удаление книги из истории удаляет её настройки. Сам файл не меняется.

## Управление

| Действие | Клавиши или жест |
| --- | --- |
| Открыть файл из библиотеки | `Ctrl+O` или `⌘O` на Mac |
| Прокрутить текст | `↑` и `↓` |
| Прокрутить почти на высоту окна | `Page Up`, `Page Down` или `Пробел` для прокрутки вниз |
| Перейти на первую или последнюю страницу | `Home` или `End` |
| Перейти по номеру | Введите номер страницы и нажмите `Enter` |
| Изменить масштаб от 100 до 400 % | **−** и **+**, жест двумя пальцами или `Ctrl` + колесо мыши на Windows и Linux |
| Вернуть масштаб по ширине или вписать страницу | Нажмите на процент масштаба вверху |
| Закрыть панель, остановить инструмент, выйти из полного экрана или вернуться в библиотеку | `Esc` |

## Сборка

Нужны CMake 3.22+, Ninja, компилятор C++20, Qt 6.5+ и DjVuLibre с заголовками. Приложение использует Qt Quick, QML, Quick Controls, Quick Dialogs, Concurrent и Qt SQL с драйвером SQLite. Для тестов нужен Qt Test.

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

## Тесты

```sh
ctest --test-dir build --output-on-failure
```

- [reader](tests/test.cpp) проверяет рендеринг, оглавление с числовыми и именованными ссылками, историю, возобновление чтения, отсутствующие и повреждённые файлы.
- [interface](tests/ui.cpp) имитирует перетаскивание, переход по оглавлению и повторное открытие из истории. Проверяет узкое окно и книгу без оглавления. Для сохранения снимков задайте `READER_SCREENSHOTS=1` перед запуском CTest.

Оба набора тестов прошли на macOS, Windows и Linux. Для тестов интерфейса использована программная отрисовка Qt без вывода окна на экран.

## Ограничения

- История хранится в `books.sqlite`, настройки сеанса в `session.ini` в каталоге данных приложения. После перемещения файла откройте его по новому пути. При аварийном завершении последние изменения позиции могут потеряться.

### Что ещё предстоит проверить

Системный диалог выбора файлов и жесты трекпада.

## Лицензия

Код приложения распространяется по [GPL-2.0-or-later](LICENSE). У Qt и DjVuLibre собственные лицензии.
