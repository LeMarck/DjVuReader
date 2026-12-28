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

Read offline with no ads or sign-up. The app interface is in Russian.

<p align="center"><a href="https://github.com/LeMarck/DjVuReader/releases/latest"><strong>Download the latest release</strong></a></p>

[Features](#features) · [Installation](#installation) · [Updates](#updates) · [Quick start](#quick-start) · [Controls](#controls) · [Developers](#developers)

[![Book with its table of contents open](docs/screenshots/reader.png)](docs/screenshots/reader.png)

## Features

- **Library.** Search recent books by title and see covers and reading progress at a glance.
- **Reading modes.** Scroll continuously, turn individual pages or view two-page spreads. Go full screen or set your own auto-scroll speed.
- **Scans.** Rotate the book, trim light margins and adjust brightness and contrast. Use the 2× magnifier to inspect fine print.
- **Themes.** Choose Light, Night or Sepia. Your choice applies throughout the app and persists across sessions.

## Screenshots

| Library | Night theme |
| --- | --- |
| [![Library](docs/screenshots/library.png)](docs/screenshots/library.png) | [![Night theme](docs/screenshots/dark.png)](docs/screenshots/dark.png) |
| **Reading view** | **Sepia** |
| [![Reading view](docs/screenshots/reading.png)](docs/screenshots/reading.png) | [![Sepia](docs/screenshots/sepia.png)](docs/screenshots/sepia.png) |
| **Reading settings** | **Updates** |
| [![Reading settings](docs/screenshots/settings.png)](docs/screenshots/settings.png) | [![Updates](docs/screenshots/updates.png)](docs/screenshots/updates.png) |

## Installation

| Platform | Download 1.1.3 | First launch |
| --- | --- | --- |
| macOS 14.4+ · Apple Silicon | [DMG](https://github.com/LeMarck/DjVuReader/releases/download/v1.1.3/DjVuReader-1.1.3-macOS-arm64.dmg) | Drag the app to Applications and open it there. |
| Windows x64 | [Installer](https://github.com/LeMarck/DjVuReader/releases/download/v1.1.3/DjVuReader-1.1.3-Windows-x64-Setup.exe) · [Portable ZIP](https://github.com/LeMarck/DjVuReader/releases/download/v1.1.3/DjVuReader-1.1.3-Windows-x64.zip) | Run the installer or extract the entire ZIP into its own folder and open `DjVuReader.exe`. |
| Linux x86-64 | [AppImage](https://github.com/LeMarck/DjVuReader/releases/download/v1.1.3/DjVuReader-1.1.3-x86_64.AppImage) | Make the file executable. Requires glibc 2.39+ and X11 or XWayland. |
| Debian 13 amd64 | [DEB](https://github.com/LeMarck/DjVuReader/releases/download/v1.1.3/djvureader_1.1.3-1_amd64.deb) | Use APT to install the package and its dependencies. |

The Windows installer is unsigned. The macOS app is signed ad hoc and lacks Apple notarization. If your system warns you, [verify the checksum and package provenance](CODE_SIGNING.md). Stop if they do not match. Keep system protections enabled. On macOS, see [Apple’s instructions](https://support.apple.com/102445).

<details>
<summary>Linux commands to run from your download folder</summary>

**AppImage**

```sh
chmod +x DjVuReader-1.1.3-x86_64.AppImage
./DjVuReader-1.1.3-x86_64.AppImage
```

**Debian 13**

```sh
sudo apt install ./djvureader_1.1.3-1_amd64.deb
```

</details>

## Updates

Click the down arrow next to the library theme button to [check for updates](docs/screenshots/updates.png) on GitHub. Startup checks are optional and off by default. Reading works offline.

Choose **Скачать и установить** (download and install) or **Позже** (later). Close other copies first. The reader downloads the package into a temporary directory, checks its size and SHA-256 against GitHub release metadata, installs it and restarts. You can cancel during the download. Approve system prompts if required.

The updater replaces a writable macOS app from its DMG, runs the Windows installer or extracts the portable ZIP with system tar.exe, replaces a writable AppImage, or uses APT and polkit on Debian 13. Keep portable installations in a dedicated directory. Use **Скачать в браузере** for manual installation. If automatic installation is unavailable or fails, use the package or release page link. See [package verification](CODE_SIGNING.md). Install 1.1.3 manually when upgrading from 1.1.2 or earlier.

## Quick start

1. Click **Открыть файл** (Open) or drag a file into the library. You can also pass a file path as the first command-line argument.
2. Scroll continuously, enter a page number at the bottom, or drag the slider. The **Содержание** button opens the outline when the document contains recognized internal page links.
3. **Close the window while reading** to reopen the same book next time. Click **←** before closing to start in the library instead.

Select a recent book to resume reading. **×** removes its history entry and leaves the original file on disk. Search recent titles with `Ctrl+F` or `⌘F` on Mac.

Open **Настройки чтения** (Reading settings) to choose a mode and adjust the image. Page settings and scrolling speed are saved per book. The magnifier and auto-scroll start disabled. Removing a book from history clears its settings.

## Controls

| Action | Key or gesture |
| --- | --- |
| Open a file from the library | `Ctrl+O` or `⌘O` on macOS |
| Scroll up or down | `↑` or `↓` |
| Scroll by almost one screen | `Page Up`, `Page Down` or `Space` to scroll down |
| Go to the first or last page | `Home` or `End` |
| Jump to a page | Type a page number and press `Enter` |
| Zoom from 100% to 400% | **−** and **+**, pinch, or `Ctrl` + mouse wheel on Windows and Linux |
| Fit width or page | Click the zoom percentage at the top |
| Dismiss a panel, stop a tool, leave full screen or return to the library | `Esc` |
| Search the library | `Ctrl+F` or `⌘F` on macOS |
| Turn pages | `←` or `→`. In single-page and spread modes, swipe horizontally at 100% zoom |
| Toggle full screen | `F11`. Click the page to reveal the controls |

## Privacy and security

Books stay on your device. The app stores history in `books.sqlite` and session settings in `session.ini` in its data directory. If you move a book, reopen it at its new location. A crash may lose your most recent position.

[Privacy](PRIVACY.md) · [Code signing and verification](CODE_SIGNING.md) · [Report a vulnerability](SECURITY.md)

## Roadmap and feedback

Plans include refining the reading controls, adding text search and improving navigation. Later priorities include bookmarks, annotations and offline text recognition.

[Changelog](CHANGELOG.md) · [Suggest a feature or report a bug](https://github.com/LeMarck/DjVuReader/issues)

## Developers

DjVu Reader uses C++20, Qt Quick, QML and DjVuLibre. Building requires Qt 6.5+, CMake 3.22+ and Ninja.

[Build](docs/BUILDING.en.md) · [Tests](docs/TESTING.en.md) · [Release process](RELEASING.md)

## License

The application code is licensed under [GPL-2.0-or-later](LICENSE). Qt and DjVuLibre have their own licenses.
