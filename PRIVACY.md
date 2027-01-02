# Privacy Policy · DjVu Reader

## Какие данные остаются на устройстве

DjVu Reader открывает книги локально, без аккаунта и рекламы. Приложение не собирает телеметрию, не отправляет отчёты о сбоях и не передаёт разработчику документы, историю чтения или настройки.

| Файл | Содержимое |
| --- | --- |
| `books.sqlite` | Пути и имена файлов, число страниц, время открытия, позиция, масштаб и путь к обложке |
| `books.before-v1.sqlite` | Резервная копия базы с прежней историей перед обновлением её структуры |
| `session.ini` | Настройки истории, локальные контрольные суммы книг для восстановления пути, язык интерфейса, тема, стартовый экран, настройки отображения, размер и положение окна, имя и координаты экрана. Для восстановления сеанса сохраняются пути к книгам в порядке вкладок и отдельно путь к последней активной книге |
| `*.png` в папке данных приложения | Миниатюры первых страниц |

Приложение не шифрует эти данные отдельно. Если вы читаете конфиденциальные документы, учитывайте, кто имеет доступ к вашей учётной записи и резервным копиям.

В библиотеке читалка получает список файлов из буфера обмена только при вставке. Команда «Скопировать путь» помещает полный путь в системный буфер обмена.

## Приватность и история

Если выбрать «Файл → Открыть без записи в историю…», читалка не сохранит новый путь, обложку, позицию и настройки книги и не добавит её в системное меню. Путь к такой книге не добавляется в список вкладок для восстановления. Прежняя запись в истории сохранится. Операционная система и окно выбора файла могут вести собственную историю.

Очистка истории после подтверждения удаляет все записи, обложки, настройки книг и резервную копию базы. Файлы книг остаются на диске. При удалении отдельной записи её данные могут остаться в резервной копии до очистки истории.

## Недавние книги в меню операционной системы

В сборках с интеграцией системного меню читалка показывает до пяти недавних книг. На macOS список доступен в Dock, пока приложение открыто. В Windows читалка передаёт имена файлов и пути для списка на панели задач. Windows может хранить эти сведения после выхода из приложения. Показ списка зависит от настроек конфиденциальности Windows.

Показ списка в Dock или на панели задач можно отключить отдельно. Книги останутся в библиотеке. В Linux читалка такой список не публикует.

При удалении книги из библиотеки читалка обновляет список. В течение шести секунд удаление можно отменить. Для синхронизации окон читалка хранит в `session.ini` временные отметки с хешем пути, временем записи и сроком действия.

Закреплёнными записями и системной историей управляет ОС. Если убрать книгу только из списка Windows, она останется в библиотеке. Чтобы книга не вернулась в список при восстановлении сеанса, читалка хранит в `session.ini` хеш пути, пока вы не откроете книгу вручную или не удалите её из истории.

## Проверка обновлений

С версии 1.1.5 при каждом запуске читалка запрашивает последний стабильный выпуск по HTTPS через [GitHub Releases API](https://api.github.com/repos/LeMarck/DjVuReader/releases/latest). Проверка обязательна для всех установок. Читалка удаляет прежнюю настройку отключения проверки.

Команды «Проверить обновления…» и «Проверить ещё раз» повторяют запрос. При повторном открытии сведений о доступном обновлении читалка показывает сохранённый результат.

GitHub видит IP-адрес и заголовки запроса, включая имя приложения DjVuReader. Сравнение версий и выбор пакета происходят на устройстве. Документы, их пути, история чтения, настройки и установленная версия в запросы не включаются.

Если между установленной и доступной версиями возможны другие выпуски, читалка в фоне загружает с `raw.githubusercontent.com` оба файла из тега доступной версии (`CHANGELOG.md` и `CHANGELOG.en.md`) независимо от языка интерфейса. Она отбирает изменения локально. Если история недоступна, читалка показывает описание последнего выпуска.

По команде «Скачать и установить» читалка загружает пакет с GitHub и его серверов раздачи файлов. По имени файла видны платформа и запрошенная версия. После сверки размера и SHA-256 читалка запрашивает у `api.github.com` коммит тега, сведения о запусках процесса выпуска и заданиях выбранного запуска. В запросах видны тег выпуска и идентификатор запуска. Проверка [происхождения пакета](CODE_SIGNING.md) выполняется до установки. При установке DEB системный менеджер пакетов может обратиться к настроенным репозиториям. Ручная загрузка открывает браузер.

Встроенный установщик использует папку `update-cache` в каталоге данных. При запуске читалка повторяет очистку помеченных временных пакетов и копий помощника Windows. При сбое в Windows резервная копия может остаться в папке обновления, а в macOS и для AppImage — в папке `.djvureader-*` рядом с приложением. Очистка пропускает файлы восстановления, неизвестные папки и загрузки из браузера.

## Удаление

Кнопка × в библиотеке убирает запись, её настройки и обложку. Оригинал остаётся на диске. Для полного сброса закройте приложение и удалите его папку данных. Если вы сами сохранили там документы, сначала перенесите их.

| ОС | Обычное расположение |
| --- | --- |
| Windows | `%APPDATA%\OpenReader\DjVuReader` |
| macOS | `~/Library/Application Support/OpenReader/DjVuReader` |
| Linux | `$XDG_DATA_HOME/OpenReader/DjVuReader` или `~/.local/share/OpenReader/DjVuReader` |

Ссылки на проект и лицензию открывают GitHub в браузере. При скачивании релизов действуют [правила GitHub](https://docs.github.com/en/site-policy/privacy-policies/github-general-privacy-statement). Системные списки недавних файлов, сетевые диски, службы синхронизации, резервные копии и проверка приложений операционной системой управляются отдельно.

## English

DjVu Reader opens books locally without an account or ads. It collects no telemetry, uploads no crash reports and sends no documents, reading history or settings to the developer.

- `books.sqlite` stores file names and paths, page counts, last-opened times, reading positions, zoom levels and cover paths. PNG files store first-page thumbnails.
- `session.ini` stores history preferences, checksums to recognize moved books, interface language, theme, startup and display preferences, window size and position, screen name and coordinates, and the paths of open books in tab order. It also stores the path of the last active book for session restore. Books opened without saving history are excluded from both records.

The app does not separately encrypt these files. For confidential documents, consider who can access your account and backups.

When you open a book without recording it in your history, the app does not save a new path, cover, position or book preferences or add the book to its system menu. Existing entries remain unchanged. Your operating system and file picker may keep separate records.

In builds with system menu integration, the app shows up to five recent books in the macOS Dock while running or sends file names and paths to the Windows Jump List. Windows may retain this information after exit. Windows privacy settings control list visibility. You can turn off the app’s list separately without removing books from your library. The app does not publish this list on Linux.

Removing a book from the library updates the list. During the six-second undo period, `session.ini` stores temporary records with a path hash, timestamp and expiry to coordinate windows. The OS manages pinned items and system history separately.

Removing a book only from the Windows Jump List keeps it in the library. To keep it off the list when restoring a session, the reader stores a path hash in `session.ini` until you reopen the book manually or remove it from history.

Before upgrading the database structure the reader saves a local copy of the previous history in `books.before-v1.sqlite`. Removing one entry leaves the backup unchanged. Confirming Clear History removes all entries, book preferences, covers and the database backup. Your original files remain on disk.

The library reads file URLs from the clipboard only when you paste. Copy Path writes the full path to the system clipboard.

Project and license links open GitHub in your browser. Since 1.1.5, the app requests the latest stable release from GitHub over HTTPS at every startup. This check is mandatory for all installations. The app removes the previous opt-out setting.

Checking manually or requesting a refresh repeats the request. Reopening an available update shows the cached result. GitHub receives your IP address and request headers including the DjVuReader user agent. Version comparison and package selection happen locally. Requests exclude your installed version, files, paths, history and settings.

If there may be intervening releases, the reader requests both `CHANGELOG.md` and `CHANGELOG.en.md` from the available version’s tag on `raw.githubusercontent.com` in the background, regardless of the interface language. It selects the relevant entries locally. If history is unavailable, the reader shows the latest release notes.

Choosing **Download and install** retrieves a temporary package from GitHub and its content delivery servers. The URL identifies the requested platform and version. After checking size and SHA-256, the reader requests the tag commit, release workflow runs and the selected run’s jobs from `api.github.com`. These requests identify the release tag and run ID. The reader checks [package provenance](CODE_SIGNING.md) before installation. APT may contact configured repositories to resolve dependencies. Manual downloads open in the browser. [GitHub Privacy Statement](https://docs.github.com/en/site-policy/privacy-policies/github-general-privacy-statement).

The built-in installer uses the `update-cache` folder in the app data directory. At startup, the reader retries cleanup of marked temporary packages and Windows helper copies. After a failure, a backup may remain in the update folder on Windows or in a `.djvureader-*` folder next to the app on macOS and for AppImage. Cleanup preserves recovery files, unknown folders and browser downloads.

Use × in the library to remove an entry, its display settings and thumbnail. The original book stays on disk. To reset all settings and history, quit the app and move any personal documents out of the data folder listed above before deleting it. System backups, recent file lists, network storage, sync services, OS security checks and GitHub downloads are outside the app’s control.
