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

**DjVu Reader is a cross-platform desktop app for reading DjVu books and scans.** Pick up where you left off. The reader remembers your page, scroll position and zoom level for each book.

Read offline with no ads or sign-up. Version 1.1.10 adds English alongside Russian.

<p align="center"><a href="https://github.com/LeMarck/DjVuReader/releases/latest"><strong>Download the latest release</strong></a></p>

[Features](#features) · [Installation](#installation) · [Updates](#updates) · [Quick start](#quick-start) · [Controls](#controls) · [Developers](#developers)

[![Book with its table of contents open](docs/screenshots/reader.png)](docs/screenshots/reader.png)

## Features

- **Library.** Search recent books by title and see covers and reading progress at a glance.
- **Reading modes.** Scroll continuously, turn individual pages or view two-page spreads. Go full screen or set your own auto-scroll speed.
- **Contents.** Open the outline to see the current section expanded and highlighted.
- **Scans.** Rotate the book, trim light margins and adjust brightness, contrast, gamma and color temperature. View individual DjVu layers. Use the 2× magnifier to inspect fine print.
- **Themes.** Choose System, Light or Dark in the library or on the reader toolbar. System follows changes to your device’s appearance without restarting the app.

## Screenshots

| Library | Dark theme |
| --- | --- |
| [![Library](docs/screenshots/library.png)](docs/screenshots/library.png) | [![Dark theme](docs/screenshots/dark.png)](docs/screenshots/dark.png) |
| **Reading view** | **Document properties** |
| [![Reading view](docs/screenshots/reading.png)](docs/screenshots/reading.png) | [![Document properties](docs/screenshots/properties.png)](docs/screenshots/properties.png) |
| **Reading settings** | **Updates** |
| [![Reading settings](docs/screenshots/settings.png)](docs/screenshots/settings.png) | [![Updates](docs/screenshots/updates.png)](docs/screenshots/updates.png) |

## Installation

| Platform | Download 1.1.10 | First launch |
| --- | --- | --- |
| macOS 14.4+ · Apple Silicon | [DMG](https://github.com/LeMarck/DjVuReader/releases/download/v1.1.10/DjVuReader-1.1.10-macOS-arm64.dmg) | Drag the app to Applications and open it there. |
| Windows x64 | [Installer](https://github.com/LeMarck/DjVuReader/releases/download/v1.1.10/DjVuReader-1.1.10-Windows-x64-Setup.exe) · [Portable ZIP](https://github.com/LeMarck/DjVuReader/releases/download/v1.1.10/DjVuReader-1.1.10-Windows-x64.zip) | Run the installer or extract the entire ZIP into its own folder and open `DjVuReader.exe`. |
| Linux x86-64 | [AppImage](https://github.com/LeMarck/DjVuReader/releases/download/v1.1.10/DjVuReader-1.1.10-x86_64.AppImage) | Make the file executable. Requires glibc 2.39+ and X11 or XWayland. |
| Debian 13 amd64 | [DEB](https://github.com/LeMarck/DjVuReader/releases/download/v1.1.10/djvureader_1.1.10-1_amd64.deb) | Use APT to install the package and its dependencies. |

The Windows installer is unsigned. The macOS app is signed ad hoc and lacks Apple notarization. If your system warns you, [verify the checksum and package provenance](CODE_SIGNING.md). Stop if they do not match. Keep system protections enabled. On macOS, see [Apple’s instructions](https://support.apple.com/102445).

<details>
<summary>Linux commands to run from your download folder</summary>

**AppImage**

```sh
chmod +x DjVuReader-1.1.10-x86_64.AppImage
./DjVuReader-1.1.10-x86_64.AppImage
```

**Debian 13**

```sh
sudo apt install ./djvureader_1.1.10-1_amd64.deb
```

</details>

## Updates

DjVu Reader checks GitHub for the latest stable release in the background every time you start the app. Starting with 1.1.5, this applies even if you previously disabled checks. To check manually on macOS, choose **DjVu Reader → Check for Updates…**. On Windows and Linux, press and release `Alt`, then choose **Help → Check for Updates…**. Reading works offline.

When an update is available, a dialog shows the release notes. Choose **Later** to close the dialog. If an update is still available, the app offers it again at the next launch. The arrow in the library appears only when an update is available. It stays visible after you choose Later and reopens the [update dialog](docs/screenshots/updates.png). Close other copies before choosing **Download and install**. Only then does the reader download the package into a temporary directory, check its size and SHA-256 against GitHub release metadata, install it and restart. A single progress bar tracks the download, verification, installation and restart. You can cancel during the download. Approve system prompts if required.

The updater replaces a writable macOS app from its DMG, runs the Windows installer or extracts the portable ZIP with system tar.exe, replaces a writable AppImage, or uses APT and polkit on Debian 13. Keep portable installations in a dedicated directory. Use **Download in browser** for manual installation. If automatic installation is unavailable or fails, use the package or release page link. See [package verification](CODE_SIGNING.md). Install the latest release manually when upgrading from 1.1.2 or earlier.

## Quick start

In 1.1.10, open **DjVu Reader → Settings…** on macOS or **File → Settings…** on Windows and Linux. If you upgraded from an earlier version, press `⌘,` or `Ctrl+,` and select **English** under **Язык интерфейса**. New installations use the first supported language in your system preferences, falling back to English.

Choose **Appearance** and **On startup** to set the theme and select **Resume reading** or **Open library**. Changes apply immediately. Opening a file directly always takes you to that book. You can also choose **Check for updates** here.

[![Settings in English](docs/screenshots/preferences-en.png)](docs/screenshots/preferences-en.png)

1. Click **Open file** or drag a file into the library. You can also pass a file path as the first command-line argument.
2. Click **Navigation** beside the progress bar to open the outline. If there is no outline, the page number field is selected. Enter a number or drag the slider to jump to a page.
3. With the default **Resume reading** option, close the window while reading to reopen the same book next time. Click **←** before closing to start in the library instead.

Select a recent book to resume reading. **×** removes its history entry and leaves the original file on disk. You have six seconds to undo the removal. To open a copied file, press Ctrl+V (⌘V on Mac) outside the search field. Search recent titles with `Ctrl+F` or `⌘F` on Mac.

Open **Reading Settings** to choose a mode and adjust the image. Page settings and scrolling speed are saved per book. The magnifier and auto-scroll start disabled. Removing a book from history clears its settings.

Open another book from **File** while reading to switch books and save your place. On Windows and Linux, press and release `Alt` to open the menu and use the arrow keys to navigate.

The top toolbar includes the magnifier and auto-scroll. Auto-scroll stops when you switch to another application. Click the arrow beside Play to change the speed. Click the ⓘ icon next to the file name to open document properties.

Click the page once to hide or restore the toolbars. While they are hidden, move the pointer to the top or bottom edge to briefly reveal the corresponding toolbar. In multi-page documents, a thin progress bar appears automatically when the bottom toolbar is hidden.

## Controls

Use `⌘` instead of `Ctrl` for keyboard shortcuts on macOS.

| Action | Key or gesture |
| --- | --- |
| Open application settings | `Ctrl+,` or `⌘,` on macOS |
| Open a file from the library or while reading | `Ctrl+O` or `⌘O` on macOS |
| Scroll up or down | `↑` or `↓` |
| Scroll by almost one screen | `Page Up`, `Page Down` or `Space` to scroll down |
| Go to the first or last page | `Home` or `End` |
| Jump to a page | Type a page number and press `Enter` |
| Zoom from 50% to 400% | **−** and **+**, pinch, or `Ctrl` + mouse wheel on Windows and Linux |
| Zoom in, zoom out or reset to 100% | `Ctrl++`, `Ctrl+-`, `Ctrl+0` |
| Fit width or whole page | `Ctrl+1` or `Ctrl+2` |
| Fit width and return to the previous view | Double-click or use Smart Zoom on a supported trackpad |
| Toggle toolbars or show them with keyboard focus | `F8` or `F6` |
| View file size, metadata, scan resolution and text layer status for the current page | `Ctrl+I` |
| Dismiss a panel, stop a tool, restore toolbars, leave full screen or return to the library | `Esc` |
| Search the library | `Ctrl+F` or `⌘F` on macOS |
| Turn pages | `←` or `→`. In single-page and spread modes, swipe horizontally at 100% zoom |
| Toggle full screen | `⌃⌘F` on macOS, `F11` on Windows and Linux. Entering full screen hides both toolbars |

The reader remembers the window size and, where supported, its position. On macOS, the red button and `⌘W` close the window and stop auto-scroll. Click the Dock icon to return to your book or library without another update check. Use `⌘M` to minimize, `⌘H` to hide the app and `⌘Q` to quit even with the window closed.

## Privacy and security

Books stay on your device. The app stores history in `books.sqlite` and session settings in `session.ini` in its data directory. If a book is unavailable, click its entry again and select the moved file. A crash may lose your most recent position.

[Privacy](PRIVACY.md) · [Code signing and verification](CODE_SIGNING.md) · [Report a vulnerability](SECURITY.md)

## Roadmap and feedback

We plan to improve reliability and expand reading preferences. Text search and better navigation within books will follow. Longer-term plans include bookmarks, annotations and offline text recognition.

[Changelog](CHANGELOG.md) · [Suggest a feature or report a bug](https://github.com/LeMarck/DjVuReader/issues)

## Developers

DjVu Reader uses C++20, Qt Quick, QML and DjVuLibre. Building requires Qt 6.5+ (6.8+ for the native macOS menu bar), CMake 3.22+ and Ninja.

[Build](docs/BUILDING.en.md) · [Tests](docs/TESTING.en.md) · [UI Kit](docs/UI-KIT.en.md) · [Release process](RELEASING.md)

## License

The application code is licensed under [GPL-2.0-or-later](LICENSE). Qt and DjVuLibre have their own licenses.
