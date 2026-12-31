# DjVu Reader · Tests

[README](../README.en.md) · [Русский](TESTING.md)

After [building the app](BUILDING.en.md), run this from the repository root

```sh
ctest --test-dir build --output-on-failure
```

- [updates](../tests/updates.cpp) covers version checks, package selection and network errors without contacting GitHub.
- [reader](../tests/test.cpp) checks rendering, numeric and named outline links, reading history, session recovery, missing files and corrupt documents.
- [interface](../tests/ui.cpp) simulates drag and drop, outline navigation and reopening a recent book. It also checks a narrow window and a book without an outline. Set `READER_SCREENSHOTS=1` before running CTest to save screenshots.

The UI tests use Qt’s software renderer and run offscreen. Check native file pickers and trackpad gestures manually.

## Code quality

Run `python3 tools/quality.py` from the repository root. It checks the working copies of files listed in the Git index. Stage new files with `git add` first. The command creates a separate `build-quality` directory for the C++ compilation database and generated Qt files.

Install the [build dependencies](BUILDING.en.md), Python 3.9+, Git and the following tools on your `PATH`. Set `CMAKE_PREFIX_PATH` for custom Qt installations. See [Code quality](../.github/workflows/quality.yml) for the Debian 13 setup.

- LLVM 19 with `clang-format` and `clang-tidy`. Formatting includes the Windows helper. Analysis uses the host configuration for application and test sources in `src` and `tests`.
- Qt 6.8.2 `qmlformat` and `qmllint` with the Qt Quick modules and Quick plugin. Check with `qmllint --list-plugins`. Use this tool version for consistent formatting even if you build with another Qt version. All `unqualified` diagnostics, including access to outer QML context names, appear at the `info` level in the terminal and CI logs even when the check passes. Other warnings fail the check.
- Ruff 0.11.12, ShellCheck and actionlint 1.7.9 for Python, shell scripts and GitHub Actions.

Run `python3 tools/quality.py --format` to format C++, QML and Python and sort Python imports. Review `git diff` and rerun the check. Run `bash tests/quality.sh` to verify that an intentional error fails the check in an isolated temporary repository.

The Linux workflow runs alongside desktop builds on PRs targeting `main` and skips post-merge pushes. Preserve the formatting commit when merging. Run `git config --local blame.ignoreRevsFile .git-blame-ignore-revs` to skip it in line history.

## Packaging and releases

Run the installer, package preparation and build selection tests separately.

```sh
PYTHONPATH=packaging python3 -m unittest discover -s tests -p 'test_*.py'
```

## Recent books in system menus

1. Open six books, including a file with spaces, Cyrillic characters and an ampersand. Open the running app’s Dock menu on macOS or the taskbar Jump List on Windows. Verify the order and the limit of five books, subject to available space. On Linux, use the existing File menu.
2. Select a book and verify that reading resumes at the saved position. On macOS, repeat after closing the window without quitting.
3. Remove a book from the library and undo the removal. Check that the entry disappears and returns. Move the file and restore its path in the library. Verify the new location. An empty history should hide the section.
4. On Windows, remove an entry only from the Jump List. Verify that the book remains in the library and restart the app. Open it manually to restore the entry. Check that the library works when Windows history is disabled.
