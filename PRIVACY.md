# Privacy Policy · DjVu Reader 1.1.1

## Какие данные остаются на устройстве

DjVu Reader открывает выбранные вами документы локально. Приложение не требует аккаунта, не содержит рекламы, не собирает телеметрию, не отправляет отчёты о сбоях и не проверяет обновления по сети. Документы, список книг и настройки не передаются разработчику.

| Файл | Содержимое |
| --- | --- |
| `books.sqlite` | Пути и имена файлов, число страниц, время открытия, позиция, масштаб и путь к обложке |
| `session.ini` | Тема, настройки отображения и путь для восстановления последнего сеанса |
| `*.png` в папке данных приложения | Миниатюры первых страниц |

Эти данные хранятся без отдельного шифрования приложения. Для конфиденциальных документов учитывайте доступ к вашей учётной записи и резервным копиям.

## Удаление

Кнопка × в библиотеке убирает запись, её настройки и обложку. Оригинал остаётся на диске. Для полного сброса закройте приложение и удалите его папку данных. Если вы сами сохранили там документы, сначала перенесите их.

| ОС | Обычное расположение |
| --- | --- |
| Windows | `%APPDATA%\OpenReader\DjVuReader` |
| macOS | `~/Library/Application Support/OpenReader/DjVuReader` |
| Linux | `$XDG_DATA_HOME/OpenReader/DjVuReader` или `~/.local/share/OpenReader/DjVuReader` |

При скачивании релизов действуют [правила GitHub](https://docs.github.com/en/site-policy/privacy-policies/github-general-privacy-statement). Системные списки недавних файлов, сетевые диски, службы синхронизации, резервные копии и проверка приложений операционной системой управляются отдельно.

## English

The reader works offline without an account, ads, analytics, crash uploads or network update checks. It does not send documents or reading history to the developer. The data folder listed above stores file names and paths, page counts, last-opened times, positions, zoom, cover locations, first-page thumbnails, display preferences and the last session. The app does not separately encrypt these files.

Use × in the library to remove an entry, its display settings and thumbnail. The original book stays on disk. To reset all settings and history, quit the app and remove the data folder above after moving any personal documents out of it. System backups, recent file lists, network storage, OS security checks and GitHub downloads are outside the app's control.
