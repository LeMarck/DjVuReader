# DjVu Reader UI Kit

Shared components live alongside the application screens in `ui/` and belong to the `Book` QML module. Register new files under `QML_FILES` in CMakeLists.txt. Tests load Main.qml directly from the source directory.

## Style

Main.qml creates one ReaderStyle per window. Components access it through `win.kit` in that window’s context. Bindings update automatically when the theme changes, including in open dialogs. Main.qml handles the system theme.

| Properties | Purpose |
| --- | --- |
| ink, muted | Main and secondary text |
| paper, soft, line | Surfaces, secondary controls and borders |
| accent, tint | Selection, focus and subtle fills |
| primary, primaryHover | Primary button background with white text |
| warning, notice, noticeBorder | Errors and notifications |
| libraryBackground, pageBackground | Library and reading area backgrounds |

Bind colors to style properties. Keep illustration colors and the color temperature gradient in their respective components.

## Components

| Component | Usage |
| --- | --- |
| ActionButton, Glyph | Set primary for the main action or secondary for a secondary action. Supply glyph and hint for icon-only buttons. The hint provides the accessible name. |
| AppSwitch | Place the label on the left and the switch on the right. Set Accessible.name for an external label. Bind checked to the screen state and update the state in onToggled. |
| SegmentedControl | Provide labels and current. Handle the selected index in onChosen. |
| AppPopup, DialogHeader | Use the shared modal frame and focus behavior. Add a patterned header separately. UpdatePanel overrides the close policy during updates. |
| SidePanel, PanelHeader | Supply viewer and set the width and edge on the screen. Place the header above the scrolling area and close the panel in onDismissed. |
| NotificationBar | Supply only message for a passive notice. Set buttonName for a dismissible warning. Set actionText and handle onTriggered for an action. The screen controls the timeout. |

## Book navigation

| Component | Usage |
| --- | --- |
| ContentsPanel | Supply `viewer`. Call `openNavigation()` to open the panel or `openSearch()` to focus the search field. The full-height panel overlays the book. Call `finishVisit()` after navigation to close the panel at window widths of 850 or less. Pages is the first tab when the book has no table of contents. |
| ThumbnailPane | Pass ContentsPanel as `panel`. Populate GridView only while the tab is visible. Load thumbnails asynchronously through `viewer.imageUrl(index, false)` with margin trimming disabled. Use SegmentedControl with reader.thumbnailColumns for 1–3 columns (default 2). Keep the current page in view when the page or column count changes. |
| SearchPane | Supply the same `panel`. When the query or either search option changes, reset `panel.matchIndex` and call `win.reader.search(query, matchCase, wholeWords)`. Escape book text before adding highlight markup. Offer the thumbnails tab when the book has no text layer. |
| PageOverlay | Supply `viewer` and a zero-based `pageIndex`. Place the overlay over the image and show it once the page loads. Use `viewer.project()` for both highlights and internal links to account for rotation and margin trimming. |

The navigation panel overlays the book. Call `panel.finishVisit()` after the reader selects a chapter, thumbnail or match. The panel closes at window widths of 850 logical pixels or less. In wider windows, search stays open. The page shifts as needed to show the match beside the panel. This temporary offset does not affect zoom or navigation history and disappears when the panel closes.

Use `viewer.pageLabel(i)` for page captions. When the label differs from the file page number, show both, for example “iv (12)”. Select only the file page number when editing the field. Pass the input to `viewer.targetPage(text)`. It accepts one-based page numbers and whole percentages from 0% to 100%.

Call `viewer.visit(i)` to record a jump in navigation history or `viewer.visitMatch(index)` for a search result. For table of contents entries and internal links, pass `true` as the second argument to `visit` to offer a return to the previous page. Ordinary scrolling leaves history unchanged.

## Verification

Build with `BUILD_TESTING=ON`, then run `python3 tools/quality.py` and `ctest --test-dir build --output-on-failure`. For visual comparisons, run ui_tests from a separate directory with `READER_SCREENSHOTS=1`, `QT_QPA_PLATFORM=offscreen`, `QT_QUICK_BACKEND=software` and `QT_QUICK_CONTROLS_STYLE=Basic`. Use the same OS and Qt version for both runs. Check light, dark and system themes, narrow windows, keyboard focus and dismissal with Escape.
