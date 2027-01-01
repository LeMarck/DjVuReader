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

[![Book with its table of contents open](docs/screenshots/reader.png)](docs/screenshots/reader.png)

## Features

- **Library.** Search recent books by title and see covers and reading progress at a glance.
- **[Privacy and history](#privacy-and-security).** Open a book without saving your progress, hide recent books in the Dock or Windows Jump List, or clear your history.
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
| **About in light mode** | **About in dark mode** |
| [![About in light mode](docs/screenshots/about-light.png)](docs/screenshots/about-light.png) | [![About in dark mode](docs/screenshots/about-dark.png)](docs/screenshots/about-dark.png) |

## Installation

| Platform | Download 1.1.12 | First launch |
| --- | --- | --- |
| macOS 14.4+ · Apple Silicon | [DMG](https://github.com/LeMarck/DjVuReader/releases/download/v1.1.12/DjVuReader-1.1.12-macOS-arm64.dmg) | Drag the app to Applications and open it there. |
| Windows x64 | [Installer](https://github.com/LeMarck/DjVuReader/releases/download/v1.1.12/DjVuReader-1.1.12-Windows-x64-Setup.exe) · [Portable ZIP](https://github.com/LeMarck/DjVuReader/releases/download/v1.1.12/DjVuReader-1.1.12-Windows-x64.zip) | Run the installer or extract the entire ZIP into its own folder and open `DjVuReader.exe`. |
| Linux x86-64 | [AppImage](https://github.com/LeMarck/DjVuReader/releases/download/v1.1.12/DjVuReader-1.1.12-x86_64.AppImage) | Make the file executable. Requires glibc 2.39+ and X11 or XWayland. |
| Debian 13 amd64 | [DEB](https://github.com/LeMarck/DjVuReader/releases/download/v1.1.12/djvureader_1.1.12-1_amd64.deb) | Use APT to install the package and its dependencies. |

The Windows installer is unsigned. The macOS app is signed ad hoc and lacks Apple notarization. If your system warns you, [verify the checksum and package provenance](CODE_SIGNING.md). Stop if they do not match. Keep system protections enabled. On macOS, see [Apple’s instructions](https://support.apple.com/102445).

<details>
<summary>Linux commands to run from your download folder</summary>

**AppImage**

```sh
chmod +x DjVuReader-1.1.12-x86_64.AppImage
./DjVuReader-1.1.12-x86_64.AppImage
```

**Debian 13**

```sh
sudo apt install ./djvureader_1.1.12-1_amd64.deb
```

</details>

## Updates

DjVu Reader checks GitHub for the latest stable release in the background every time you start the app. Starting with 1.1.5, this applies even if you previously disabled checks. To check manually on macOS, choose **DjVu Reader → Check for Updates…**. On Windows and Linux, press and release `Alt`, then choose **Help → Check for Updates…**. Reading works offline.

When an update is available, a dialog shows the release notes in your interface language. If you skipped releases, the dialog groups changes by version. If the history is unavailable, you still see the latest release notes. If a translation is missing, the reader shows the available text. Versions up to 1.1.10 display Russian notes only.

Choose **Later** to close the dialog. If an update is still available, the app offers it again at the next launch. The arrow in the library appears only when an update is available. It stays visible after you choose Later and reopens the [update dialog](docs/screenshots/updates.png). Close other copies before choosing **Download and install**. Only then does the reader download the package into a temporary directory, check its size, SHA-256 and build provenance against GitHub metadata, install it and restart. A single progress bar tracks the download, verification, installation and restart. You can cancel during the download. Approve system prompts if required.

The updater replaces a writable macOS app from its DMG, runs the Windows installer or extracts the portable ZIP with system tar.exe, replaces a writable AppImage, or uses APT and polkit on Debian 13. Keep portable installations in a dedicated directory. If automatic installation is unavailable, use the package or release page link. If installation of a verified package fails, the dialog offers **Download in browser**. If verification fails, check again later. See [package verification](CODE_SIGNING.md). Install the latest release manually when upgrading from 1.1.2 or earlier.

## Quick start

Open **DjVu Reader → Settings…** on macOS or **File → Settings…** on Windows and Linux. If the interface is in Russian, press `⌘,` on macOS or `Ctrl+,` on Windows and Linux, then select **English** under **Язык интерфейса**. New installations use the first supported language in your system preferences, falling back to English.

Choose **Appearance** and **On startup** to set the theme and select **Resume reading** or **Open library**. Changes apply immediately. Opening a file directly always takes you to that book.

[![Settings in English](docs/screenshots/preferences-en.png)](docs/screenshots/preferences-en.png)

1. Click **Open file** or drag a file into the library. You can also pass a file path as the first command-line argument.
2. Click **Navigation** beside the progress bar to open the outline. If there is no outline, the page number field is selected. Enter a number or drag the slider to jump to a page.
3. With the default **Resume reading** option, close the window while reading to reopen the same book next time. Click **←** before closing to start in the library instead.

Select a recent book to resume reading. **×** removes its history entry and leaves the original file on disk. You have six seconds to undo the removal. To open a copied file, press Ctrl+V (⌘V on Mac) outside the search field. Search recent titles with `Ctrl+F` or `⌘F` on Mac.

Open **Reading Settings** to choose a mode and adjust the image. Page settings and scrolling speed are saved per book. The magnifier and auto-scroll start disabled. Removing a book from history clears its settings.

Use **File** to switch books. If the file you’re reading changes on disk, the reader offers to reload it and keep your place. On Windows and Linux, press and release `Alt` to open the menu and use the arrow keys to navigate.

The top toolbar includes the magnifier and auto-scroll. Auto-scroll stops when you switch to another application. Click the arrow beside Play to change the speed. Click the ⓘ icon next to the file name to open document properties.

Under **Reading → Page theme**, choose **Match app** to follow the interface, including system theme changes. Choose **Light** or **Dark** to override it for this book. Dark pages use light text and retain saturated colours. For photos and diagrams, use Light to keep the original colours.

At 100% zoom, pages fit narrow windows and keep side margins in wider windows. Use **−** and **+** for preset zoom levels or pinch for smooth zooming.

In **Two pages**, turn on **Separate cover** to display page 1 alone, then pages 2–3, 4–5 and so on. Turn it off to start with pages 1–2. The reader remembers this choice for each book.

In full screen, the toolbars hide after five seconds of inactivity. Click the page once to hide or restore the toolbars. While they are hidden, move the pointer to the top or bottom edge to briefly reveal the corresponding toolbar. In multi-page documents, a thin progress bar appears automatically when the bottom toolbar is hidden.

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
| Toggle full screen | `⌃⌘F` on macOS, `F11` on Windows and Linux |

The reader remembers the window size and, where supported, its position. On macOS, the red button and `⌘W` close the window and stop auto-scroll. Click the Dock icon to return to your book or library without another update check. Use `⌘M` to minimize, `⌘H` to hide the app and `⌘Q` to quit even with the window closed.

## Privacy and security

Choose **File → Open Without Saving History…** for a single reading session. The app skips saving the file path, cover, position and book settings. It leaves any existing history entry unchanged and skips adding the book to the system menu. Your operating system may keep its own history.

In **Settings → Privacy & History**, you can hide the reader’s list of recent books in the macOS Dock or Windows Jump List. Your library and reading positions stay intact. To remove all entries, covers, positions, individual book settings and the database backup, choose **Clear History** and confirm. Your DjVu files stay on disk.

The app keeps history in `books.sqlite` and settings in `session.ini` on your device. It backs up the database before changing its structure. If the app crashes while reopening a book, the next launch takes you to the library. If a book has moved, click its entry again and select the file in its new location.

[Privacy](PRIVACY.md) · [Code signing and verification](CODE_SIGNING.md) · [Report a vulnerability](SECURITY.md)

## Roadmap and feedback

We plan to expand reading preferences. Text search and better navigation within books will follow. Longer-term plans include bookmarks, annotations and offline text recognition.

[Changelog](CHANGELOG.en.md) · [Earlier releases in Russian](CHANGELOG.md) · [Suggest a feature or report a bug](https://github.com/LeMarck/DjVuReader/issues)

## Developers

DjVu Reader uses C++20, Qt Quick, QML and DjVuLibre. Building requires Qt 6.5+ (6.8+ for the native macOS menu bar), CMake 3.22+ and Ninja.

[Build](docs/BUILDING.en.md) · [Tests](docs/TESTING.en.md) · [UI Kit](docs/UI-KIT.en.md) · [Release process](RELEASING.md)

## License

The application code is licensed under [GPL-2.0-or-later](LICENSE). Qt and DjVuLibre have their own licenses.
