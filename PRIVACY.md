# Privacy Policy · DjVu Reader

## Какие данные остаются на устройстве

DjVu Reader открывает выбранные вами документы локально. Приложение не требует аккаунта, не содержит рекламы, не собирает телеметрию, не отправляет отчёты о сбоях. Документы, список книг и настройки не передаются разработчику.

| Файл | Содержимое |
| --- | --- |
| `books.sqlite` | Пути и имена файлов, число страниц, время открытия, позиция, масштаб и путь к обложке |
| `books.before-v1.sqlite` | Резервная копия базы с прежней историей перед обновлением её структуры |
| `session.ini` | Настройки истории, локальные контрольные суммы книг для восстановления пути, язык интерфейса, тема, стартовый экран, настройки отображения, размер и положение окна, имя и координаты экрана и путь для восстановления последнего сеанса |
| `*.png` в папке данных приложения | Миниатюры первых страниц |

Эти данные хранятся без отдельного шифрования приложения. Для конфиденциальных документов учитывайте доступ к вашей учётной записи и резервным копиям.

## Приватность и история

При открытии через «Файл → Открыть без записи в историю…» читалка не сохраняет новый путь, обложку, позицию чтения и настройки этой книги, не добавляет её в системное меню. Если книга уже была в истории, прежняя запись сохранится. Операционная система и системное окно выбора файла могут вести собственную историю.

Очистка истории после подтверждения удаляет все записи, обложки, настройки книг и резервную копию базы. Файлы книг остаются на диске. При удалении отдельной записи её данные могут остаться в резервной копии до очистки истории.

## Недавние книги в меню операционной системы

В сборках с интеграцией системного меню приложение показывает до пяти книг из истории. На macOS меню доступно в Dock во время работы приложения. В Windows читалка передаёт оболочке имена файлов и пути к ним для списка на панели задач. Windows может хранить эти сведения и после выхода из приложения. Показ зависит от настроек конфиденциальности Windows.

Показ книг в Dock и меню значка приложения на панели задач Windows можно отключить отдельно. При этом читалка убирает свой список из меню, сохраняя книги в библиотеке. В Linux читалка не публикует такой список.

Удаление книги из библиотеки обновляет список приложения. Для согласования нескольких окон в течение шести секунд отмены `session.ini` содержит временные отметки с хешем пути, временем записи и сроком действия. Записи, закреплённые пользователем, и собственная история ОС управляются отдельно. Если убрать книгу только из списка Windows, она останется в библиотеке. Чтобы не возвращать её при восстановлении сеанса, читалка сохраняет в `session.ini` отметку с хешем пути до повторного открытия книги вручную или удаления записи из истории.

## Проверка обновлений

По команде меню «Проверить обновления…» или кнопке «Проверить ещё раз» приложение обращается по HTTPS к [GitHub Releases API](https://api.github.com/repos/LeMarck/DjVuReader/releases/latest). С версии 1.1.5 приложение также выполняет этот запрос при каждом запуске. Автопроверка обязательна для всех установок. Предыдущая настройка удаляется.

GitHub видит IP-адрес и заголовки запроса, включая имя приложения DjVuReader. Сравнение версий и выбор пакета происходят на устройстве. Документы, их пути, история чтения, настройки и установленная версия в запросы не включаются.

Если между установленной и доступной версиями могли быть другие выпуски, читалка в фоне запрашивает у `raw.githubusercontent.com` файлы `CHANGELOG.md` и `CHANGELOG.en.md` из тега доступной версии. Обе языковые версии загружаются независимо от языка интерфейса. Читалка отбирает изменения локально. Если историю получить не удалось, она показывает описание последнего выпуска.

По команде «Скачать и установить» читалка загружает пакет с GitHub и его серверов раздачи файлов. По имени файла видны платформа и запрошенная версия. После сверки размера и SHA-256 читалка запрашивает у `api.github.com` коммит тега, сведения о запусках процесса выпуска и заданиях выбранного запуска. В запросах видны тег выпуска и идентификатор запуска. Проверка [происхождения пакета](CODE_SIGNING.md) выполняется до установки. При установке DEB системный менеджер пакетов может обратиться к настроенным репозиториям. Ручная загрузка открывает браузер.

Встроенный установщик использует папку `update-cache` в каталоге данных. При запуске читалка повторяет очистку помеченных временных пакетов и копий помощника Windows. При сбое в Windows резервная копия может остаться в папке обновления, а в macOS и для AppImage — в папке `.djvureader-*` рядом с приложением. Очистка пропускает файлы восстановления, неизвестные папки и загрузки из браузера.

В библиотеке приложение читает список файлов из буфера обмена только при вставке. Команда «Скопировать путь» помещает полный путь в системный буфер обмена.

## Удаление

Кнопка × в библиотеке убирает запись, её настройки и обложку. Оригинал остаётся на диске. Для полного сброса закройте приложение и удалите его папку данных. Если вы сами сохранили там документы, сначала перенесите их.

| ОС | Обычное расположение |
| --- | --- |
| Windows | `%APPDATA%\OpenReader\DjVuReader` |
| macOS | `~/Library/Application Support/OpenReader/DjVuReader` |
| Linux | `$XDG_DATA_HOME/OpenReader/DjVuReader` или `~/.local/share/OpenReader/DjVuReader` |

Ссылки на проект и лицензию открывают GitHub в браузере. При скачивании релизов действуют [правила GitHub](https://docs.github.com/en/site-policy/privacy-policies/github-general-privacy-statement). Системные списки недавних файлов, сетевые диски, службы синхронизации, резервные копии и проверка приложений операционной системой управляются отдельно.

## English

The reader works offline without an account, ads, analytics or crash uploads. It does not send documents or reading history to the developer. The data folder listed above stores file names and paths, page counts, last-opened times, positions, zoom, cover locations, first-page thumbnails, interface language, startup and display preferences, window size and position, screen name and coordinates and the last session. The app does not separately encrypt these files.

When you open a book without recording it in your history, the app does not save a new path, cover, position or book preferences or add the book to its system menu. Existing entries remain unchanged. Your operating system and file picker may keep separate records.

The app can show up to five recent books in the macOS Dock while running or send file names and paths to the Windows Jump List, which may persist after exit. You can turn this off separately to remove the app's list while keeping your library. Windows privacy settings, pinned items and system history are managed separately. The app does not publish this list on Linux. It uses hashed paths in `session.ini` to coordinate pending removals and remember entries hidden in Windows.

Before upgrading the database structure the reader saves a local copy of the previous history in `books.before-v1.sqlite`. Removing one entry leaves the backup unchanged. Confirming Clear History removes all entries, book preferences, covers and the database backup. Your original files remain on disk.

The app saves local file checksums to recognize moved books. The library reads file URLs from the clipboard only when you paste. Copy Path writes the full path to the system clipboard.

The project and license links open GitHub in your browser. The app requests the latest stable release from GitHub over HTTPS when you check for updates. Reopening an available update shows the cached result until you request a refresh. Since 1.1.5, the app also checks on every startup. This applies to everyone. The previous opt-out setting is removed. GitHub receives your IP address and request headers including the DjVuReader user agent. Version comparison and package selection happen locally. The request excludes your installed version, files, paths, history and settings.

If there may be intervening releases, the reader requests both `CHANGELOG.md` and `CHANGELOG.en.md` from the available version’s tag on `raw.githubusercontent.com` in the background, regardless of the interface language. It selects the relevant entries locally. If history is unavailable, the reader shows the latest release notes.

Choosing **Download and install** retrieves a temporary package from GitHub and its content delivery servers. The URL identifies the requested platform and version. After checking size and SHA-256, the reader requests the tag commit, release workflow runs and the selected run’s jobs from `api.github.com`. These requests identify the release tag and run ID. The reader checks [package provenance](CODE_SIGNING.md) before installation. APT may contact configured repositories to resolve dependencies. Manual downloads open in the browser. [GitHub Privacy Statement](https://docs.github.com/en/site-policy/privacy-policies/github-general-privacy-statement).

The built-in installer uses the `update-cache` folder in the app data directory. At startup, the reader retries cleanup of marked temporary packages and Windows helper copies. After a failure, a backup may remain in the update folder on Windows or in a `.djvureader-*` folder next to the app on macOS and for AppImage. Cleanup preserves recovery files, unknown folders and browser downloads.

Use × in the library to remove an entry, its display settings and thumbnail. The original book stays on disk. To reset all settings and history, quit the app and remove the data folder above after moving any personal documents out of it. System backups, recent file lists, network storage, OS security checks and GitHub downloads are outside the app's control.
