# DjVu Reader

Локальная читалка DjVu для Qt 6. Интерфейс на русском языке. Файлы и история не передаются по сети.

## Как читать

Выберите «Открыть» или перетащите файл из файлового менеджера. Можно передать путь первым аргументом командной строки. Нажмите на запись в списке недавних книг, чтобы продолжить чтение. Крестик убирает книгу из истории и сохраняет исходный файл.

В читалке нажмите ☰ для перехода по встроенному оглавлению. Кнопка появляется при наличии внутренних ссылок на страницы. Для перехода по номеру введите его в нижнее поле и нажмите Enter или используйте ползунок. Прокрутка доступна с клавиатуры, мышью и касанием. Масштаб меняется кнопками, жестом двумя пальцами и через Ctrl + колесо. Нажатие на процент масштаба возвращает режим по ширине с ограничением ширины страницы на широких экранах.

Стрелка назад возвращает в библиотеку. Если закрыть окно прямо во время чтения, при запуске откроется та же книга. История хранится в books.sqlite, настройки сеанса в session.ini внутри QStandardPaths::AppDataLocation. Прокрутка сохраняется после паузы 180 мс и при уходе из приложения. При аварийном завершении последние изменения могут потеряться.

## Сборка

Нужны CMake 3.22+, компилятор C++20, Qt 6.5+ с Quick Controls, QML, Quick Dialogs, Sql с драйвером SQLite, Concurrent и Test, а также DjVuLibre с заголовками. Команды запускаются из папки проекта. Сборку и установку выполняйте в разных каталогах.

### macOS

На Apple Silicon проверено с Qt 6.12.1, DjVuLibre 3.5.30 и Apple Clang 21.

```sh
brew install cmake ninja qtbase qtdeclarative qtsvg djvulibre
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
open build/DjVuReader.app
cmake --install build --prefix "$PWD/dist"
```

### Linux

Для Ubuntu 24.04 установите пакеты build-essential, ninja-build, cmake, qt6-base-dev, qt6-declarative-dev, libqt6sql6-sqlite, qml6-module-qtquick, qml6-module-qtquick-controls, qml6-module-qtquick-dialogs, qml6-module-qtquick-layouts, qml6-module-qtquick-templates, qml6-module-qtquick-window, qml6-module-qtqml-workerscript и libdjvulibre-dev. Если версия системной Qt ниже 6.5, установите Qt 6.8+ из Qt Online Installer и используйте её bin/qt-cmake вместо cmake при конфигурации.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
./build/DjVuReader
```

### Windows

Используйте Developer PowerShell для Visual Studio 2022, Qt для MSVC x64 и DjVuLibre для той же архитектуры. Подставьте локальные пути. DJVU_INCLUDE указывает на каталог, содержащий libdjvu/ddjvuapi.h. При динамической линковке скопируйте DLL DjVuLibre и её зависимости рядом с exe, включая тестовые программы, или добавьте их каталог в PATH.

```powershell
$env:PATH = "C:\Qt\6.8.3\msvc2022_64\bin;C:\djvu\bin;$env:PATH"
qt-cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DDJVU_INCLUDE=C:/djvu/include -DDJVU_LIB=C:/djvu/lib/libdjvulibre.lib
cmake --build build
ctest --test-dir build --output-on-failure
cmake --install build --prefix dist
```

### Android

Нужны JDK, Android SDK, совместимый с выбранной Qt NDK, настольная Qt и Qt для Android той же версии. Используйте собранную под нужную ABI библиотеку DjVuLibre с PIC. Удобнее использовать статический архив со встроенным JPEG или со всеми зависимостями, явно указанными при линковке. Готовые библиотеки для Android в проект не входят.

```sh
"$QT_ANDROID/bin/qt-cmake" -S . -B build-android -G Ninja \
  -DQT_HOST_PATH="$QT_HOST" -DANDROID_ABI=arm64-v8a \
  -DANDROID_SDK_ROOT="$ANDROID_SDK_ROOT" -DANDROID_NDK_ROOT="$ANDROID_NDK_ROOT" \
  -DDJVU_INCLUDE="$DJVU_ANDROID/include" -DDJVU_LIB="$DJVU_ANDROID/lib/libdjvulibre.so" \
  -DBUILD_TESTING=OFF
cmake --build build-android --target apk
```

Для варианта с .so используйте самодостаточную библиотеку с соответствующим SONAME. Qt упакует её в APK через QT_ANDROID_EXTRA_LIBS. На Android документ из content URI импортируется в закрытый каталог приложения. Это обеспечивает повторное открытие после перезапуска. Изменения оригинала появятся после повторного импорта. Удаление записи из истории не очищает импорт. Для составных документов из нескольких файлов предварительно объедините страницы в один DjVu.

## Проверки

- reader проверяет рендеринг, вложенное оглавление с числовыми и именованными ссылками, историю, возобновление, выход в библиотеку, пропавшие и испорченные документы.
- interface загружает QML в режиме offscreen, имитирует перетаскивание и открытие из истории, нажимает кнопку оглавления и пункт списка, проверяет возврат и сохранение позиции, переключается на узкое окно и книгу без оглавления.
- tests/book.djvu и tests/single.djvu созданы специально для тестов из монохромных прямоугольников. Для сохранения снимков экранов задайте READER_SCREENSHOTS=1 при запуске ctest.

Сборки Windows, Linux и Android требуют проверки на целевых системах. Тесты интерфейса не автоматизируют системный диалог и физические жесты. Перед выпуском проверьте эти сценарии на устройствах. Инсталляторы, публикация в магазинах и подпись сертификатами разработчика не настроены.

Исходный код приложения распространяется на условиях GPL-2.0-or-later. См. LICENSE. Qt и DjVuLibre имеют собственные лицензии.
