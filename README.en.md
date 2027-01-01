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

**DjVu Reader is a cross-platform desktop app for reading DjVu books and scans.** Pick up where you left off. By default, the reader remembers your page, scroll position and zoom level for each book.

Read offline with no ads or sign-up. The interface is available in English and Russian.

<p align="center"><a href="https://github.com/LeMarck/DjVuReader/releases/latest"><strong>Download the latest release</strong></a></p>

[Features](#features) · [Installation](#installation) · [Updates](#updates) · [Quick start](#quick-start) · [Controls](#controls) · [Developers](#developers)

**[Search and navigation](#search-and-navigation)** let you find a phrase, browse page thumbnails and return to your previous reading position.

[![Navigation panel in DjVu Reader 1.2.0](docs/screenshots/navigation.png)](docs/screenshots/navigation.png)

## Features

- **Library.** Search recent books by title and see covers and reading progress at a glance.
- **[Privacy and history](#privacy-and-security).** Open a book without saving your progress, hide recent books in the Dock or Windows Jump List, or clear your history.
- **Reading modes.** Scroll continuously, turn individual pages or view two-page spreads. Go full screen or set your own auto-scroll speed.
- **Contents.** Open the outline to see the current section expanded and highlighted.
- **Scans.** Rotate the book, trim light margins and adjust brightness, contrast, gamma and color temperature. View individual DjVu layers. Use the 2× magnifier to inspect fine print.
- **Night reading.** Under **Reading → Page theme**, choose **Dark** for light text on a dark background. Illustrations retain their saturated colors. For diagrams and photos where exact colors matter, choose **Light**. The reader saves your choice for each book. Choose **Match app** to follow the interface theme.

| Library | Dark theme |
| --- | --- |
| [![Recent books and reading progress](docs/screenshots/library.png)](docs/screenshots/library.png) | [![Reading in dark mode](docs/screenshots/dark.png)](docs/screenshots/dark.png) |

## Installation

| Platform | Download 1.2.0 | First launch |
| --- | --- | --- |
| macOS 14.4+ · Apple Silicon | [DMG](https://github.com/LeMarck/DjVuReader/releases/download/v1.2.0/DjVuReader-1.2.0-macOS-arm64.dmg) | Drag the app to Applications and open it there. |
| Windows x64 | [Installer](https://github.com/LeMarck/DjVuReader/releases/download/v1.2.0/DjVuReader-1.2.0-Windows-x64-Setup.exe) · [Portable ZIP](https://github.com/LeMarck/DjVuReader/releases/download/v1.2.0/DjVuReader-1.2.0-Windows-x64.zip) | Run the installer or extract the entire ZIP into its own folder and open `DjVuReader.exe`. |
| Linux x86-64 | [AppImage](https://github.com/LeMarck/DjVuReader/releases/download/v1.2.0/DjVuReader-1.2.0-x86_64.AppImage) | Make the file executable. Requires glibc 2.39+ and X11 or XWayland. |
| Debian 13 amd64 | [DEB](https://github.com/LeMarck/DjVuReader/releases/download/v1.2.0/djvureader_1.2.0-1_amd64.deb) | Use APT to install the package and its dependencies. |

The Windows installer is unsigned. The macOS app is signed ad hoc and lacks Apple notarization. If your system warns you, [verify the checksum and package provenance](CODE_SIGNING.md). Stop if they do not match. Keep system protections enabled. On macOS, see [Apple’s instructions](https://support.apple.com/102445).

<details>
<summary>Linux commands to run from your download folder</summary>

**AppImage**

```sh
chmod +x DjVuReader-1.2.0-x86_64.AppImage
./DjVuReader-1.2.0-x86_64.AppImage
```

**Debian 13**

```sh
sudo apt install ./djvureader_1.2.0-1_amd64.deb
```

</details>

## Updates

DjVu Reader checks GitHub for a new stable release at startup. To check manually on macOS, choose **DjVu Reader → Check for Updates…**. On Windows and Linux, press and release `Alt`, then choose **Help → Check for Updates…**.

Close other copies of the app and choose **Download and install**. The reader verifies the package before installation. To postpone the update, choose **Later**. Click the arrow in the library to reopen the dialog. See [package verification and recovery](CODE_SIGNING.md).

## Quick start

1. **Open a book.** Click **Open file**, drag a file into the library or paste a copied file with `Ctrl+V` (`⌘V` on Mac) outside the search field. You can also pass a file path as the first command-line argument.
2. **Find a page.** Type a page number or percentage and press `Enter`, or drag the slider. Click **Navigation** beside the progress bar to browse chapters and thumbnails. Press `Ctrl+F` (`⌘F` on Mac) to search the book.
3. **Set up your reading view.** Open **Reading** to choose a page layout, page theme and image settings. In **Two pages** mode, turn on **Separate cover** to display page 1 alone, then pages 2–3, 4–5 and so on.
4. **Pick up where you left off.** With the default **Resume reading** option, close the window with your book open. To start in the library next time, click **←** on the top toolbar before closing.

To change the language, appearance or startup screen, open **DjVu Reader → Settings…** on macOS or **File → Settings…** on Windows and Linux. If the interface is in Russian, press `⌘,` on macOS or `Ctrl+,` on Windows and Linux, then select **English** under **Язык интерфейса**. Press and release `Alt` to show the menu on Windows and Linux. Use **File → Open…** to switch books while reading.

In the library, press `Ctrl+F` (`⌘F` on Mac) to search by title. Clicking **×** removes a book’s history entry and settings. You have six seconds to undo the removal. The file stays on disk.

### Search and navigation

Click **Navigation** beside the progress bar to open the panel on the left. In narrow windows, the panel closes after you select a result. In wide windows, search stays open. If a match would be hidden, the page shifts into view without changing the zoom level. Closing the panel restores the usual alignment.

- **Pages.** Books without a table of contents open the panel in thumbnail view. Choose 1, 2 or 3 pages per row and click a thumbnail to open that page. The default is 2. The app remembers your choice.
- **Search.** Press `Ctrl+F` (`⌘F` on Mac) and type a word or phrase. You can match case or limit results to whole words. The reader shows the match count and text snippets. Matches are highlighted on the page when the file includes word or line coordinates. Select a snippet to jump to a match. A `+` after the count means the results are incomplete. Try a more specific query. Search uses the embedded DjVu text layer. For scans without one, choose **Show thumbnails**.
- **Page number or percentage.** Type `75%` in the page field and press `Enter` to jump three quarters of the way through the book. Use `0%` and `100%` for the first and last pages. In `iv (12)`, `iv` is the page label and `12` is its position in the file. Enter `12` to open it.
- **Navigation history.** After you follow an internal link or select a chapter, a button briefly appears to take you back. **Go → Back** and **Go → Forward** restore your position and zoom level. They also work after you select a search result or enter a page number. Scrolling leaves your navigation history unchanged.

Hover over the reading percentage to see how many pages remain in the chapter when chapter boundaries are known.

### While reading

The top toolbar includes document properties (ⓘ), a magnifier and auto-scroll. Click the arrow beside Play to change the speed. The reader saves the speed for each book and pauses auto-scroll when you switch apps.

At 100% zoom, pages fit narrow windows. **Single** and **Two pages** modes also use the available height, including in full screen. Hiding the toolbars keeps the page size unchanged. Use **−** and **+** for preset zoom levels or pinch for smooth zooming.

In full screen, the toolbars hide after five seconds of inactivity. Click the page to hide or restore them. Move the pointer to the top or bottom edge to briefly reveal the corresponding toolbar. In multi-page books, a thin progress bar appears when the bottom toolbar is hidden.

## Controls

Use `⌘` instead of `Ctrl` for keyboard shortcuts on macOS.

| Action | Key or gesture |
| --- | --- |
| Open application settings | `Ctrl+,` or `⌘,` on macOS |
| Open a file from the library or while reading | `Ctrl+O` or `⌘O` on macOS |
| Scroll up or down | `↑` or `↓` |
| Scroll by almost one screen | `Page Up`, `Page Down` or `Space` to scroll down |
| Go to the first or last page | `Home` or `End` |
| Jump to a page | Type a page number or percentage and press `Enter` |
| Zoom from 50% to 400% | **−** and **+**, pinch, or `Ctrl` + mouse wheel on Windows and Linux |
| Zoom in, zoom out or reset to 100% | `Ctrl++`, `Ctrl+-`, `Ctrl+0` |
| Fit width or whole page | `Ctrl+1` or `Ctrl+2` |
| Fit width and return to the previous view | Double-click or use Smart Zoom on a supported trackpad |
| Toggle toolbars or show them with keyboard focus | `F8` or `F6` |
| View file size, metadata, scan resolution and text layer status for the current page | `Ctrl+I` |
| Dismiss a panel, stop a tool, restore toolbars, leave full screen or return to the library | `Esc` |
| Search the library | `Ctrl+F` or `⌘F` on macOS |
| Turn pages | `←` or `→`. In single-page and spread modes, swipe horizontally at 100% zoom |
| Toggle full screen | `⌃⌘F` on macOS, `F11` on Windows and Linux |

On macOS, press `⌘W` to close the window, `⌘M` to minimize it or `⌘Q` to quit. Click the Dock icon to resume reading after closing the window.

**Search and navigation shortcuts**

| Action | Windows and Linux | macOS |
| --- | --- | --- |
| Search the open book | `Ctrl+F` | `⌘F` |
| Next or previous match | `F3` or `Shift+F3` | `⌘G` or `⇧⌘G` |
| Go back or forward in navigation history | `Alt+←` or `Alt+→` | `⌘[` or `⌘]` |

In the book search field, press `Enter` for the next match or `Shift+Enter` for the previous one. You can also use the side buttons on your mouse to go back and forward in navigation history.

## Privacy and security

Choose **File → Open Without Saving History…** for a single reading session. The app skips saving the file path, cover, position and book settings. It leaves any existing history entry unchanged and skips adding the book to the system menu. Your operating system may keep its own history.

In **Settings → Privacy & History**, you can hide the reader’s list of recent books in the macOS Dock or Windows Jump List. Your library and reading positions stay intact. To remove all entries, covers, positions, individual book settings and the database backup, choose **Clear History** and confirm. Your DjVu files stay on disk.

The app keeps history in `books.sqlite` and settings in `session.ini` on your device. It backs up the database before changing its structure. If the app crashes while reopening a book, the next launch takes you to the library. If a book has moved, click its entry again and select the file in its new location.

[Privacy](PRIVACY.md) · [Code signing and verification](CODE_SIGNING.md) · [Report a vulnerability](SECURITY.md)

## Roadmap and feedback

Next, we plan to show page previews over the progress bar and internal links. Longer-term plans include multiple open documents, bookmarks, annotations and offline text recognition.

[Changelog](CHANGELOG.en.md) · [Earlier releases in Russian](CHANGELOG.md) · [Suggest a feature or report a bug](https://github.com/LeMarck/DjVuReader/issues)

## Developers

DjVu Reader uses C++20, Qt Quick, QML and DjVuLibre. Building requires Qt 6.5+ (6.8+ for the native macOS menu bar), CMake 3.22+ and Ninja.

[Build](docs/BUILDING.en.md) · [Tests](docs/TESTING.en.md) · [UI Kit](docs/UI-KIT.en.md) · [Release process](RELEASING.md)

## License

The application code is licensed under [GPL-2.0-or-later](LICENSE). Qt and DjVuLibre have their own licenses.
