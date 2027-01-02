<p align="center">
  <img src="assets/DjVuReader.png" width="128" height="128" alt="DjVu Reader">
</p>

<h1 align="center">DjVu Reader</h1>

<p align="center"><a href="README.md">Русский</a> · <strong>English</strong></p>

<p align="center">
  <a href="https://github.com/LeMarck/DjVuReader/releases/latest"><img src="https://img.shields.io/github/v/release/LeMarck/DjVuReader?color=197565" alt="Latest release"></a>
  <a href="https://github.com/LeMarck/DjVuReader/actions/workflows/desktop.yml"><img src="https://github.com/LeMarck/DjVuReader/actions/workflows/desktop.yml/badge.svg?branch=main" alt="Build and tests"></a>
  <img src="https://img.shields.io/badge/desktop-macOS%20%7C%20Windows%20%7C%20Linux-375569" alt="macOS, Windows, Linux">
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-GPL--2.0--or--later-555555" alt="GPL-2.0-or-later"></a>
</p>

**DjVu Reader** is an app for reading DjVu books and scanned documents on macOS, Windows and Linux.

You can search the text, navigate by chapter or thumbnail, and read single pages or two-page spreads. By default, the app remembers the page, scroll position, zoom level and reading settings for each book.

<p align="center"><a href="https://github.com/LeMarck/DjVuReader/releases/latest"><strong>Download the latest release</strong></a></p>

[Features](#features) · [Installation](#installation) · [Updates](#updates) · [Quick start](#quick-start) · [Controls](#controls) · [Developers](#developers)

[![Alice’s Adventures in Wonderland in two-page view](docs/screenshots/reading.png)](docs/screenshots/reading.png)

*Lewis Carroll, [Alice’s Adventures in Wonderland](https://commons.wikimedia.org/wiki/File:Carroll_-_Alice%27s_adventures_in_Wonderland,_1866.djvu), 1866. Illustrations by John Tenniel.*

## Features

- **Library.** Browse book covers and reading progress, or search by title.
- **[Tabs](#tabs).** Switch between books without losing your place in each one.
- **[Search and navigation](#search-and-navigation).** Search for words and phrases in books with a text layer. The outline highlights the current section. Navigation history lets you return to your previous position.
- **Reading modes.** Continuous scrolling, single pages and two-page spreads all support full screen and auto-scroll.
- **Scans.** Rotate pages, trim light margins and adjust brightness, contrast, gamma and color temperature. Inspect details with the 2× magnifier or view individual DjVu layers.
- **Night reading.** In **Reading → Page theme**, choose **Dark** for light text on a dark background. Illustrations retain saturated colors. Choose **Light** for accurate colors or **Match app** to follow the interface theme.
- **[Privacy and history](#privacy-and-security).** Open a book without adding it to your reading history.

| Library | Dark theme |
| --- | --- |
| [![Recent books and reading progress](docs/screenshots/library-en.png)](docs/screenshots/library-en.png) | [![Reading in dark mode](docs/screenshots/dark.png)](docs/screenshots/dark.png) |

## Installation

| Platform | Download 1.2.2 | First launch |
| --- | --- | --- |
| macOS 14.4+ · Apple Silicon | [DMG](https://github.com/LeMarck/DjVuReader/releases/download/v1.2.2/DjVuReader-1.2.2-macOS-arm64.dmg) | Drag the app to Applications and open it there. |
| Windows x64 | [Installer](https://github.com/LeMarck/DjVuReader/releases/download/v1.2.2/DjVuReader-1.2.2-Windows-x64-Setup.exe) · [Portable ZIP](https://github.com/LeMarck/DjVuReader/releases/download/v1.2.2/DjVuReader-1.2.2-Windows-x64.zip) | Run the installer or extract the entire ZIP into its own folder and open `DjVuReader.exe`. |
| Linux x86-64 | [AppImage](https://github.com/LeMarck/DjVuReader/releases/download/v1.2.2/DjVuReader-1.2.2-x86_64.AppImage) | Make the file executable. Requires glibc 2.39+ and X11 or XWayland. |
| Debian 13 amd64 | [DEB](https://github.com/LeMarck/DjVuReader/releases/download/v1.2.2/djvureader_1.2.2-1_amd64.deb) | Use APT to install the package and its dependencies. |

The Windows installer is unsigned. The macOS app is signed ad hoc and lacks Apple notarization. If your system warns you, [verify the checksum and package provenance](CODE_SIGNING.md). Stop if they do not match. Keep system protections enabled. On macOS, see [Apple’s instructions](https://support.apple.com/102445).

<details>
<summary>Linux commands to run from your download folder</summary>

**AppImage**

```sh
chmod +x DjVuReader-1.2.2-x86_64.AppImage
./DjVuReader-1.2.2-x86_64.AppImage
```

**Debian 13**

```sh
sudo apt install ./djvureader_1.2.2-1_amd64.deb
```

</details>

## Updates

DjVu Reader checks GitHub for a new stable release at startup. To check manually on macOS, choose **DjVu Reader → Check for Updates…**. On Windows and Linux, press and release `Alt`, then choose **Help → Check for Updates…**.

Close other copies of the app and choose **Download and install**. The reader verifies the package before installation. If you choose **Later**, click the arrow in the library to reopen the dialog. See [package verification and recovery](CODE_SIGNING.md).

## Quick start

1. Click **Open file** or drag a book into the library.
2. Enter a page number or percentage and press `Enter`. You can also drag the slider or open the [navigation panel](#search-and-navigation).
3. Open **Reading** to choose a layout, page theme and image settings. In **Two pages** mode, enable **Separate cover** to display page 1 alone, then pages 2–3, 4–5 and so on.
4. Choose **Resume reading** to restore your tabs and return to the last book on startup. If you return to the library before quitting or select **Open library** in settings, the app starts without tabs.

**Opening files.** In the library, paste a copied file with `Ctrl+V` (`⌘V` on Mac) outside the search field. From the command line, pass the file path as the first argument. To open another book while reading, choose **File → Open…**.

**Settings.** To change the language, appearance or startup screen, open **DjVu Reader → Settings…** on macOS or **File → Settings…** on Windows and Linux. If the interface is in Russian, press `⌘,` on macOS or `Ctrl+,` on Windows and Linux, then select **English** under **Язык интерфейса**.

[![App settings](docs/screenshots/preferences-en.png)](docs/screenshots/preferences-en.png)

**Library.** Click **×** to remove a book’s history entry and settings. You have six seconds to undo the removal. The file stays on disk.

### Tabs

Open a second book or drag several files into the window. Tabs appear at the top. Each book keeps its own reading position, zoom and settings. If the tabs don’t fit, click **All Tabs**.

Click **+** to open the library. A check mark indicates an open book. Click **←** to return to your book without choosing another one. A lock on a tab means the book is open without saving history. These tabs are not restored after you quit.

### Search and navigation

Click **Navigation** beside the progress bar to open the panel on the left. In narrow windows, the panel closes after you select a result. In wide windows, search stays open. If the panel covers a match, the page shifts temporarily without changing the zoom level.

- **Pages.** Books without a table of contents open the panel in thumbnail view. Choose 1, 2 or 3 pages per row and click a thumbnail to open that page. The default is 2. The app remembers your choice.
- **Search.** Search requires an embedded DjVu text layer. Highlighting also requires word or line coordinates. Press `Ctrl+F` (`⌘F` on Mac) and enter a word or phrase. Use **Match case** or **Whole words** to narrow the results. Click a snippet to jump to a match. In the search field, press `Enter` for the next match or `Shift+Enter` for the previous one. A `+` after the count means only some matches are shown. For scans without a text layer, choose **Show thumbnails**.
- **Page number or percentage.** Type `75%` in the page field and press `Enter` to jump three quarters of the way through the book. Use `0%` and `100%` for the first and last pages. In `iv (12)`, `iv` is the page label and `12` is its position in the file. Enter `12` to open it.
- **Progress bar.** Hover over the bar to see a thumbnail and page number. Drag the slider and release it to open the selected page. Press `Esc` while dragging to cancel.
- **Internal links.** Hover over a link to preview the top of the linked page. Previewing a page leaves your reading position and navigation history unchanged.
- **Navigation history.** **Go → Back** and **Go → Forward** restore your position and zoom after you follow a link, select a chapter or search result, enter a page number, or drag the slider. A temporary return button also appears after you follow a link or select a chapter. Scrolling leaves your history unchanged.

Hover over the reading percentage to see how many pages remain in the chapter when chapter boundaries are known.

| Page thumbnails | Search results |
| --- | --- |
| [![Page thumbnails](docs/screenshots/reader-en.png)](docs/screenshots/reader-en.png) | [![Search results](docs/screenshots/navigation-en.png)](docs/screenshots/navigation-en.png) |

### While reading

Click **ⓘ** on the top toolbar to view the file size, metadata and scan resolution, and check whether the current page has a text layer.

The same toolbar includes a magnifier and auto-scroll. Click the arrow beside Play to change the speed. The reader saves the speed for each book and pauses auto-scroll when you switch apps.

At 100% zoom, pages fit the width of narrow windows. **Single** and **Two pages** modes also account for the available height. Hiding the toolbars keeps the page size unchanged. To fit the page manually, choose **View → Fit Width** or **View → Fit Page**.

In full screen, the toolbars hide after five seconds of inactivity. Click the page to hide or restore them. Move the pointer to the top or bottom edge to briefly reveal the corresponding toolbar. In multi-page books, a thin progress bar appears when the bottom toolbar is hidden.

Depending on the context, `Esc` dismisses a panel, stops a tool, restores hidden toolbars, leaves full screen or returns to the library.

| Reading settings | Document properties |
| --- | --- |
| [![Reading settings](docs/screenshots/settings-en.png)](docs/screenshots/settings-en.png) | [![Document properties](docs/screenshots/properties-en.png)](docs/screenshots/properties-en.png) |

## Controls

**Application and reading**

| Action | Windows and Linux | macOS |
| --- | --- | --- |
| Open settings | `Ctrl+,` | `⌘,` |
| Open a file from the library or while reading | `Ctrl+O` | `⌘O` |
| Open document properties | `Ctrl+I` | `⌘I` |
| Scroll up or down | `↑` or `↓` | `↑` or `↓` |
| Scroll up by almost one screen | `Page Up` | `Page Up` |
| Scroll down by almost one screen | `Page Down` or `Space` | `Page Down` or `Space` |
| Go to the first or last page | `Home` or `End` | `Home` or `End` |
| Go to the entered page number or percentage | `Enter` | `Enter` |
| Turn pages | `←` or `→` | `←` or `→` |
| Zoom in, zoom out or reset to 100% | `Ctrl++`, `Ctrl+-`, `Ctrl+0` | `⌘+`, `⌘−`, `⌘0` |
| Hide or show toolbars | `F8` | `F8` |
| Show toolbars and focus the controls | `F6` | `F6` |
| Dismiss a panel or exit a mode | `Esc` | `Esc` |
| Toggle full screen | `F11` | `⌃⌘F` |

**Tabs, search and navigation**

| Action | Windows and Linux | macOS |
| --- | --- | --- |
| Choose a book from the library for a new tab | `Ctrl+T` | `⌘T` |
| Close the current tab while reading | `Ctrl+W` | `⌘W` |
| Next or previous tab | `Ctrl+Tab` or `Ctrl+Shift+Tab` | `⌃Tab` or `⌃⇧Tab` |
| Select a tab by number | `Ctrl+1–9` | `⌘1–9` |
| Search by title in the library or find text in the open book | `Ctrl+F` | `⌘F` |
| Next or previous match | `F3` or `Shift+F3` | `⌘G` or `⇧⌘G` |
| Go back or forward in navigation history | `Alt+←` or `Alt+→` | `⌘[` or `⌘]` |

**Mouse and trackpad**

- **Turn pages.** Swipe horizontally at 100% zoom in single-page or spread mode.
- **Zoom from 50% to 400%.** Click **−** or **+** for preset levels or pinch for smooth zooming. On Windows and Linux, you can also hold `Ctrl` and scroll the mouse wheel.
- **Fit width.** Double-click the page or use Smart Zoom on a supported trackpad. Repeat to return to the previous view.
- **Navigation history.** Use the side buttons on your mouse to go back or forward.

**Mac window controls.** Press `⇧⌘W` while reading or `⌘W` in the library to close the window. Press `⌘M` to minimize it or `⌘Q` to quit. Click the Dock icon to resume reading after closing the window.

## Privacy and security

You can read books offline. The app contacts GitHub at startup to check for updates.

**File → Open Without Saving History…** applies until you close the selected book. The app skips saving its path, cover, position and settings, and leaves it out of the system menu. Any existing history entry stays unchanged. Your operating system may keep its own history.

Under **Settings → Privacy & History** you can manage recent books and saved data.

- On macOS, turn off **Show recent books in the Dock**. On Windows, turn off **Show recent books in the taskbar menu**. Your library and reading positions stay intact.
- Choose **Clear History** and confirm to remove all entries, covers, positions, individual book settings and the database backup. Your DjVu files stay on disk.

The app keeps history in `books.sqlite` and settings in `session.ini` on your device. It backs up the database before changing its structure. If the app crashes while reopening a book, the next launch takes you to the library. If a book has moved, click its entry again and select the file in its new location.

[Privacy](PRIVACY.md) · [Code signing and verification](CODE_SIGNING.md) · [Report a vulnerability](SECURITY.md)

## Roadmap and feedback

Planned features include support for multiple open documents, bookmarks, annotations and offline text recognition.

[Changelog](CHANGELOG.en.md) · [Earlier releases in Russian](CHANGELOG.md) · [Suggest a feature or report a bug](https://github.com/LeMarck/DjVuReader/issues) · [Contributing](CONTRIBUTING.en.md)

## Developers

DjVu Reader uses C++20, Qt Quick, QML and DjVuLibre. Building requires Qt 6.5+ (6.8+ for the native macOS menu bar), CMake 3.22+ and Ninja.

[Build](docs/BUILDING.en.md) · [Tests](docs/TESTING.en.md) · [UI Kit](docs/UI-KIT.en.md) · [Release process](RELEASING.md)

## License

The application code is licensed under [GPL-2.0-or-later](LICENSE). Qt and DjVuLibre have their own licenses.
