#pragma once
#include <atomic>
#include <thread>
#include <future>

// The reader must exit before its Windows DLLs can be replaced. Continue its
// progress display on a separate message loop while the helper waits for NSIS.
class UpdateProgress {
    enum Phase { Installing, Restarting, Complete, Closed };
    std::atomic<Phase> phase{Installing};
    const bool dark;
    const bool english;
    std::thread ui;
    Phase shown = Installing;
    ULONGLONG started = 0;

    static LRESULT CALLBACK windowProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
        if (msg == WM_NCCREATE) {
            auto data = reinterpret_cast<CREATESTRUCTW *>(lp);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(data->lpCreateParams));
        }
        auto self = reinterpret_cast<UpdateProgress *>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (msg == WM_CLOSE)
            return 0;
        if (msg == WM_PAINT && self) {
            self->paint(hwnd);
            return 0;
        }
        return DefWindowProcW(hwnd, msg, wp, lp);
    }
    void paint(HWND hwnd) {
        PAINTSTRUCT ps{};
        auto screen = BeginPaint(hwnd, &ps);
        RECT r{};
        GetClientRect(hwnd, &r);
        auto dc = CreateCompatibleDC(screen);
        auto bitmap = CreateCompatibleBitmap(screen, r.right, r.bottom);
        auto old = SelectObject(dc, bitmap);
        auto brush = static_cast<HBRUSH>(GetStockObject(DC_BRUSH));
        SelectObject(dc, brush);
        SelectObject(dc, GetStockObject(NULL_PEN));
        SetDCBrushColor(dc, dark ? RGB(32, 39, 41) : RGB(255, 255, 255));
        FillRect(dc, &r, brush);
        const auto scale = [&](int n) { return MulDiv(n, r.right, 460); };
        auto font = CreateFontW(-scale(15), 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0,
                                CLEARTYPE_QUALITY, 0, L"Segoe UI");
        SelectObject(dc, font);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, dark ? RGB(240, 243, 245) : RGB(25, 41, 44));
        RECT text{scale(22), scale(16), r.right, scale(44)};
        const wchar_t *label = english ? L"Update installed" : L"Обновление установлено";
        if (shown == Installing)
            label = english ? L"Installing update…" : L"Устанавливаем обновление…";
        else if (shown == Restarting)
            label = english ? L"Restarting app…" : L"Перезапускаем приложение…";
        DrawTextW(dc, label, -1, &text, DT_SINGLELINE | DT_VCENTER);
        const double t = double(GetTickCount64() - started) / (shown == Installing ? 30000 : 10000);
        const double left = t < 1 ? 1 - t : 0;
        const double eased = 1 - left * left * left;
        const double fraction = shown == Installing   ? .75 + .19 * eased
                                : shown == Restarting ? .95 + .04 * eased
                                                      : 1;
        const auto track = [&](COLORREF color, double part) {
            SetDCBrushColor(dc, color);
            RoundRect(dc, scale(22), scale(56), scale(22) + int(scale(416) * part), scale(62), scale(6),
                      scale(6));
        };
        track(dark ? RGB(53, 64, 68) : RGB(223, 230, 231), 1);
        track(dark ? RGB(104, 222, 197) : RGB(8, 120, 103), fraction);
        BitBlt(screen, 0, 0, r.right, r.bottom, dc, 0, 0, SRCCOPY);
        SelectObject(dc, old);
        DeleteDC(dc);
        DeleteObject(font);
        DeleteObject(bitmap);
        EndPaint(hwnd, &ps);
    }
    struct Location {
        DWORD pid;
        HMONITOR monitor;
    };
    static BOOL CALLBACK locate(HWND window, LPARAM data) {
        auto &location = *reinterpret_cast<Location *>(data);
        DWORD pid = 0;
        GetWindowThreadProcessId(window, &pid);
        if (pid != location.pid || !IsWindowVisible(window) || IsIconic(window) ||
            GetWindow(window, GW_OWNER))
            return TRUE;
        location.monitor = MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST);
        return FALSE;
    }
    void display(DWORD pid, std::promise<bool> ready) {
        Location location{pid, nullptr};
        EnumWindows(locate, reinterpret_cast<LPARAM>(&location));
        if (!location.monitor) {
            POINT cursor{};
            GetCursorPos(&cursor);
            location.monitor = MonitorFromPoint(cursor, MONITOR_DEFAULTTONEAREST);
        }
        MONITORINFO screen{};
        screen.cbSize = sizeof(screen);
        if (!GetMonitorInfoW(location.monitor, &screen)) {
            ready.set_value(false);
            return;
        }
        const RECT area = screen.rcWork;
        WNDCLASSW cls{};
        cls.lpfnWndProc = windowProc;
        cls.hInstance = GetModuleHandleW(nullptr);
        cls.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
        cls.lpszClassName = L"DjVuReaderUpdateProgress";
        if (!RegisterClassW(&cls)) {
            ready.set_value(false);
            return;
        }
        auto dc = GetDC(nullptr);
        const int dpi = GetDeviceCaps(dc, LOGPIXELSX);
        ReleaseDC(nullptr, dc);
        RECT r{0, 0, MulDiv(460, dpi, 96), MulDiv(84, dpi, 96)};
        AdjustWindowRect(&r, WS_CAPTION, FALSE);
        const int w = r.right - r.left, h = r.bottom - r.top;
        started = GetTickCount64();
        auto hwnd = CreateWindowW(
            cls.lpszClassName, L"DjVu Reader", WS_CAPTION, area.left + (area.right - area.left - w) / 2,
            area.top + (area.bottom - area.top - h) / 2, w, h, nullptr, nullptr, cls.hInstance, this);
        if (!hwnd) {
            ready.set_value(false);
            return;
        }
        ShowWindow(hwnd, SW_SHOWNOACTIVATE);
        UpdateWindow(hwnd);
        ready.set_value(true);
        while (true) {
            auto next = phase.load();
            if (next == Closed)
                break;
            if (next != shown) {
                shown = next;
                started = GetTickCount64();
            }
            MSG msg{};
            while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
                DispatchMessageW(&msg);
            InvalidateRect(hwnd, nullptr, FALSE);
            UpdateWindow(hwnd);
            if (shown == Complete) {
                Sleep(240);
                break;
            }
            MsgWaitForMultipleObjects(0, nullptr, FALSE, 40, QS_ALLINPUT);
        }
        DestroyWindow(hwnd);
    }

public:
    UpdateProgress(bool night, bool useEnglish) : dark(night), english(useEnglish) {}
    bool show(DWORD pid) {
        SetProcessDPIAware();
        std::promise<bool> ready;
        auto painted = ready.get_future();
        ui = std::thread(&UpdateProgress::display, this, pid, std::move(ready));
        return painted.get();
    }
    void restarting() { phase = Restarting; }
    void complete() { phase = Complete; }
    ~UpdateProgress() {
        if (phase != Complete)
            phase = Closed;
        if (ui.joinable())
            ui.join();
    }
};
