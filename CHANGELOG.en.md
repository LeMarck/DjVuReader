# Changelog

## 1.2.2 — Tabs and session restore

- To switch tabs by number, press Ctrl+1–9 on Windows and Linux or ⌘1–9 on Mac. Fit Width (formerly Ctrl+1 or ⌘1) and Fit Page (formerly Ctrl+2 or ⌘2) are still available in the View menu.
- Open a second book or drag several files into the window. Press Ctrl+Tab to switch tabs. Each book keeps its own reading position and zoom.
- While reading on Mac, press ⌘W to close the tab or ⇧⌘W to close the window. On Windows and Linux, press Ctrl+W to close the tab.
- Resume reading now restores your tabs on startup, except for books opened without saving history. If you return to the library before quitting, the app starts in the library next time.

## 1.2.1 — Page previews

- Hover over the progress bar or drag the slider to see a thumbnail and page number.
- Release the slider to open the selected page, or press Esc while dragging to cancel. After jumping to a page, use Back to return to your previous position.
- Hover over an internal link to preview the top of the linked page. Previewing a page keeps your place and leaves your navigation history unchanged.

## 1.2.0 — Search and navigation

- Navigation brings together the outline, thumbnails and search. Books without an outline open the panel on the Pages tab. Choose 1, 2 or 3 pages per row. The reader remembers your choice.
- Search the embedded DjVu text layer by word or phrase. Filter by case or whole words. When word or line coordinates are available, the reader highlights matches. In wide windows, the page shifts as needed to show the match beside the search panel.
- Follow internal links and use Back and Forward in the Go menu to restore your position and zoom. A temporary return button appears after following a link or choosing a chapter.
- Enter a percentage such as 75% in the page field. Page labels appear alongside file numbers. Hover over the reading percentage to see how many pages remain in the chapter when its boundaries are known.
- At 100% zoom, single pages and spreads now use the available window height, including in full screen. The reader keeps your place as you resize the window.
- The app icon and the logo in the library and About window have a new design.
- The update dialog groups changes from skipped releases. For subsequent in-app updates, the reader checks package provenance and can restore the previous version after a confirmed startup failure.

## 1.1.12 — Reading preferences

- Pages follow the app theme by default. Choose Light or Dark under Reading → Page theme for an individual book. Dark pages now retain saturated colours in illustrations.
- In full screen, toolbars hide after five seconds of inactivity. Click the page or press F8 to show them again. In a regular window, toolbars stay visible until you hide them.
- Two-page mode can show the cover on its own. New books start with the cover followed by pages 2–3. Existing two-page layouts keep their previous page pairs.
- Pages adapt to narrow windows and keep the selected zoom when you widen the window or enter full screen. Choose Fit Width to fill the extra space. Zoom buttons and keyboard shortcuts stop at exactly 100% after fitting to width or using a gesture.
- In Reading, switches line up on the right, rotation has its own row, and Page theme and DjVu layer use matching drop-down lists.

## 1.1.11 — Privacy, history and reliability

- Choose File → Open Without Saving History… to read a book once without saving its path, cover or reading position. Any existing history entry stays unchanged.
- Under Settings → Privacy & History, you can hide recent books in the macOS Dock or Windows Jump List. You can also clear your history after confirming. Your books stay on disk.
- If the open file changes on disk, the reader offers to reload it and keep your place.
- If the app crashes while reopening a book, the next launch takes you to the library. The reader also backs up the database before changing its structure.
- Starting with this version, the reader shows future release notes in your preferred interface language. Switching languages updates the text without another request to GitHub.
