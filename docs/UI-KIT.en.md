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
| NotificationBar | Supply message and buttonName. Set actionText and handle onTriggered for an action. The screen controls the timeout. |

## Verification

Build with `BUILD_TESTING=ON`, then run `python3 tools/quality.py` and `ctest --test-dir build --output-on-failure`. For visual comparisons, run ui_tests from a separate directory with `READER_SCREENSHOTS=1`, `QT_QPA_PLATFORM=offscreen`, `QT_QUICK_BACKEND=software` and `QT_QUICK_CONTROLS_STYLE=Basic`. Use the same OS and Qt version for both runs. Check light, dark and system themes, narrow windows, keyboard focus and dismissal with Escape.
