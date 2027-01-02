# DjVu Reader · Tests

[README](../README.en.md) · [Русский](TESTING.md)

After [building the app](BUILDING.en.md), run CTest from the repository root.

```sh
ctest --test-dir build --output-on-failure
```

- [updates](../tests/updates.cpp) checks version comparisons, package selection and network errors without contacting GitHub.
- [rollback](../tests/rollback.cpp) checks early process exit, startup confirmation and timeouts.
- [reader](../tests/test.cpp) checks rendering, numeric and named outline links, reading history, session recovery, missing files and corrupt documents.
- [interface](../tests/ui.cpp) covers drag and drop, outline navigation, reopening recent books, search, percentage input and navigation history. It also checks that opening the panel preserves the reading position and that the current thumbnail frame stays visible when changing column counts in a narrow window.

In a window 480 logical pixels wide, `progressPreview` checks previews of the first and last pages in spread mode, cancellation with `Esc` while dragging and navigation on release. The `navigationRoutes` test checks that hovering over the link on page 52 previews page 170 without changing the reading position or history. Clicking the link opens page 170.

At a window width of 1,024 logical pixels, the tests check that the entire phrase is visible beside the search panel at 175% zoom on the left page of a spread and 100% on the right. Closing the panel clears the offset. Reopening it reveals the selected match. At 850 pixels, selecting a result closes the panel.

UI tests run offscreen with Qt’s software renderer. Set `READER_SCREENSHOTS=1` before running CTest to save screenshots. Check native file pickers and trackpad gestures manually.

The 201-page [navigation.djvu](../tests/navigation.djvu) uses the label iv on pages 12 and 13, links page 52 to 170 and includes searchable text on pages 54 and 170. The 1,000-page [scans.djvu](../tests/scans.djvu) has no text layer or outline and contains an illustration on page 997. Tests use temporary profiles and verify settings by reloading a profile within the same process.

## Tabs and session restore

The `tabSession`, `privateTabs` and `failedTabInBatch` tests cover restoration, privacy and file errors. Use `tabControls` and `tabOverflow` for the interface. Check the following scenarios separately in a native window.

1. Upgrade from 1.2.1 and check that one book reopens. Drop two books and a corrupt file into the window. Both books should open. Set different positions and zoom levels, switch tabs and restart with Resume reading enabled. Check tab order, active book and positions.
2. Delete one file before startup. Check that the other tabs return. Repeat with a private tab and verify that its path was not added to the session. Check that no tabs reopen after quitting from the library or with Open library selected.
3. Open books with similar long names. At widths of 480, 799 and 800 logical pixels, check All Tabs, active tab visibility and keyboard focus. Click the boundary between the close button and title. The adjacent tab should stay open. Repeat in both themes and languages.
4. Compare the [shortcuts](../README.en.md#controls) with the menus and help panel. Open two books at different zoom levels. Press Ctrl+1 and Ctrl+2 on Windows and Linux or ⌘1 and ⌘2 on Mac. Check that each shortcut selects the corresponding tab at its saved zoom level. Press Ctrl+9 or ⌘9. The tab and zoom should stay unchanged.
5. Test Fit Width and Fit Page in the View menu on all platforms. On Mac, check that ⌘W closes the tab while reading and the window in the library.

## Code quality

Run `python3 tools/quality.py` from the repository root. It checks the working copies of files listed in the Git index. Stage new files with `git add` first. The command creates a separate `build-quality` directory for the C++ compilation database and generated Qt files.

Install the [build dependencies](BUILDING.en.md), Python 3.9+, Git and the following tools on your `PATH`. Set `CMAKE_PREFIX_PATH` for custom Qt installations. See [Code quality](../.github/workflows/quality.yml) for the Debian 13 setup.

- LLVM 19 with `clang-format` and `clang-tidy`. Formatting includes the Windows helper. Analysis uses the host configuration for application and test sources in `src` and `tests`.
- Qt 6.8.2 `qmlformat` and `qmllint` with the Qt Quick modules and Quick plugin. Check the plugin with `qmllint --list-plugins`. Use these tool versions even when building with another Qt version. The terminal and CI logs show `unqualified` diagnostics, including access to outer QML contexts, as `info`. Other warnings fail the check.
- Ruff 0.11.12, ShellCheck and actionlint 1.7.9 for Python, shell scripts and GitHub Actions.

Run `python3 tools/quality.py --format` to format C++, QML and Python and sort Python imports. Review `git diff` and rerun the check. Run `bash tests/quality.sh` to verify that an intentional error fails the check in an isolated temporary repository.

The Linux workflow runs alongside desktop builds on PRs targeting `main` and skips post-merge pushes. Preserve the formatting commit when merging. Run `git config --local blame.ignoreRevsFile .git-blame-ignore-revs` to skip it in line history.

## Packaging and releases

Run the installer, package preparation and build selection tests separately.

```sh
PYTHONPATH=packaging python3 -m unittest discover -s tests -p 'test_*.py'
```

## Recent books in system menus

1. Open six different books. Include a filename with spaces, Cyrillic characters and `&`. Open the running app’s Dock menu on macOS or its Jump List on Windows. Check the order and limit of five books, subject to available space. On Linux, use **File → Open Recent**.
2. Select a book and verify that reading resumes at the saved position. On macOS, repeat after closing the window without quitting.
3. Remove a book from the library and undo the removal. Check that the entry disappears and returns. Move the file and restore its path in the library. Verify the new location. An empty history should hide the section.
4. On Windows, remove an entry only from the Jump List. Verify that the book remains in the library and restart the app. Open it manually to restore the entry. Check that the library works when Windows history is disabled.
