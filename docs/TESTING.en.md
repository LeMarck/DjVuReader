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

## Packaging and releases

Run the installer, package preparation and build selection tests separately.

```sh
PYTHONPATH=packaging python3 -m unittest discover -s tests -p 'test_*.py'
```
