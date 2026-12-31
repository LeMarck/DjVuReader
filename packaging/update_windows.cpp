// Standalone helper copied to the private download directory. It must not
// depend on Qt or MinGW DLLs that are about to be replaced.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "update_progress.h"
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
#include <stdexcept>

namespace fs = std::filesystem;
using std::wstring;
struct StillRunning {};

static bool run(const fs::path &program, const wstring &args, bool wait = true) {
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    auto line = L"\"" + program.wstring() + L"\" " + args;
    if (!CreateProcessW(program.c_str(), line.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr,
                        program.parent_path().c_str(), &startup, &process))
        return false;
    CloseHandle(process.hThread);
    DWORD code = 0;
    if (wait) {
        if (WaitForSingleObject(process.hProcess, 300000) != WAIT_OBJECT_0) {
            CloseHandle(process.hProcess);
            throw StillRunning{};
        }
        if (!GetExitCodeProcess(process.hProcess, &code))
            code = 1;
    }
    CloseHandle(process.hProcess);
    return code == 0;
}

static void checkPath(const fs::path &path) {
    const DWORD attr = GetFileAttributesW(path.c_str());
    if (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_REPARSE_POINT))
        throw std::runtime_error("unexpected link");
    if (fs::is_regular_file(path) && fs::hard_link_count(path) != 1)
        throw std::runtime_error("unexpected hard link");
}

static void install(const fs::path &payload, const fs::path &exe, bool setup, UpdateProgress &progress) {
    const auto temp = payload.parent_path();
    const auto source = temp / L"DjVu Reader", backup = temp / L"backup", root = exe.parent_path();
    checkPath(root);
    if (fs::exists(source) || !fs::create_directory(backup))
        throw std::runtime_error("staging");
    if (!setup) {
        wchar_t system[MAX_PATH]{};
        if (!GetSystemDirectoryW(system, MAX_PATH))
            throw std::runtime_error("system");
        if (!run(fs::path(system) / L"tar.exe",
                 L"-xf \"" + payload.wstring() + L"\" -C \"" + temp.wstring() + L"\"") ||
            !run(source / L"DjVuReader.exe", L"--check-tls"))
            throw std::runtime_error("zip");
    }

    // Never walk the user's install directory. Back up only the managed files.
    std::ifstream manifest((setup ? root : source) / L"package-files.txt");
    std::vector<fs::path> paths;
    std::string line;
    while (std::getline(manifest, line)) {
        const auto rel = fs::u8path(line);
        if (rel.empty() || rel.has_root_path() || line.find(':') != std::string::npos)
            throw std::runtime_error("invalid manifest");
        auto path = root;
        for (const auto &part : rel) {
            if (part == L"." || part == L"..")
                throw std::runtime_error("invalid component");
            path /= part;
            checkPath(path);
        }
        paths.push_back(rel);
    }
    if (!manifest.eof() || paths.empty())
        throw std::runtime_error("missing manifest");
    if (setup)
        paths.push_back(L"Uninstall.exe");
    for (const auto &rel : paths) {
        checkPath(root / rel);
        if (fs::exists(root / rel)) {
            fs::create_directories((backup / rel).parent_path());
            fs::copy_file(root / rel, backup / rel);
        }
    }
    try {
        if (setup) {
            if (!run(payload, L"/S /D=" + root.wstring()))
                throw std::runtime_error("setup");
        } else {
            for (const auto &rel : paths) {
                fs::create_directories((root / rel).parent_path());
                fs::copy_file(source / rel, root / rel, fs::copy_options::overwrite_existing);
            }
        }
        if (!run(exe, L"--check-tls"))
            throw std::runtime_error("launch");
    } catch (const StillRunning &) {
        // NSIS may still be writing. Preserve the backup and avoid racing its writes.
        throw;
    } catch (...) {
        bool restored = true;
        for (const auto &rel : paths) {
            std::error_code ec;
            if (fs::exists(backup / rel))
                fs::copy_file(backup / rel, root / rel, fs::copy_options::overwrite_existing, ec);
            else
                fs::remove(root / rel, ec);
            if (ec)
                restored = false;
        }
        if (!restored)
            throw std::runtime_error("restore");
        throw;
    }
    {
        progress.restarting();
        const auto id = std::to_wstring(GetCurrentProcessId());
        const auto name = L"Local\\DjVuReaderReady-" + id;
        HANDLE ready = CreateEventW(nullptr, TRUE, FALSE, name.c_str());
        if (!ready || !run(exe, L"--updated " + id, false) ||
            WaitForSingleObject(ready, 30000) != WAIT_OBJECT_0)
            throw std::runtime_error("restart");
        CloseHandle(ready);
        progress.complete();
    }
    std::error_code ec;
    if (!setup)
        fs::remove_all(source, ec);
    fs::remove_all(backup, ec);
}

int wmain(int argc, wchar_t **argv) {
    if (argc < 6 || argc > 9)
        return 2;
    bool test = false, dark = false, english = false;
    for (int i = 6; i < argc; ++i) {
        const wstring option = argv[i];
        if (option == L"--test" && !test)
            test = true;
        else if (option == L"--dark" && !dark)
            dark = true;
        else if (option == L"--en" && !english)
            english = true;
        else
            return 2;
    }
    const wstring id = argv[5];
    if (id.size() != 32 || id.find_first_not_of(L"0123456789abcdef") != wstring::npos)
        return 2;
    const fs::path payload = argv[3], exe = argv[4];
    try {
        const wstring mode = argv[2];
        if (!exe.is_absolute() || exe.filename() != L"DjVuReader.exe" || !payload.is_absolute() ||
            !fs::equivalent(payload.parent_path(), fs::current_path()) || !fs::is_regular_file(payload))
            return 2;
        HANDLE lock = CreateMutexW(nullptr, TRUE, L"Local\\OpenReader.DjVuReader.Update");
        if (!lock || GetLastError() == ERROR_ALREADY_EXISTS) {
            if (!test)
                MessageBoxW(nullptr,
                            english ? L"Another copy is already installing an update."
                                    : L"Другая копия уже устанавливает обновление.",
                            L"DjVu Reader", MB_OK | MB_ICONINFORMATION);
            return 3;
        }
        const DWORD pid = std::stoul(argv[1]);
        HANDLE app = OpenProcess(SYNCHRONIZE, FALSE, pid);
        if (!app)
            return 3;
        UpdateProgress progress(dark, english);
        if (!progress.show(pid)) {
            CloseHandle(app);
            return 3;
        }
        HANDLE painted = OpenEventW(EVENT_MODIFY_STATE, FALSE, (L"Local\\DjVuReaderProgress-" + id).c_str());
        HANDLE proceed = OpenEventW(SYNCHRONIZE, FALSE, (L"Local\\DjVuReaderProceed-" + id).c_str());
        HANDLE stop = OpenEventW(SYNCHRONIZE, FALSE, (L"Local\\DjVuReaderStop-" + id).c_str());
        // Only the reader owns the readiness deadline. The process handle
        // also wakes us if the reader crashes before sending its decision.
        const HANDLE signalsToWait[] = {proceed, stop, app};
        const bool authorized = painted && proceed && stop && SetEvent(painted) &&
                                WaitForMultipleObjects(3, signalsToWait, FALSE, INFINITE) == WAIT_OBJECT_0;
        if (painted)
            CloseHandle(painted);
        if (proceed)
            CloseHandle(proceed);
        if (stop)
            CloseHandle(stop);
        if (!authorized) {
            CloseHandle(app);
            return 3;
        }
        const auto result = WaitForSingleObject(app, 30000);
        CloseHandle(app);
        if (result != WAIT_OBJECT_0)
            throw std::runtime_error("timeout");
        if (mode == L"setup" && payload.extension() == L".exe")
            install(payload, exe, true, progress);
        else if (mode == L"zip" && payload.extension() == L".zip")
            install(payload, exe, false, progress);
        else
            return 2;
        std::error_code ec;
        fs::remove(payload, ec);
        return 0;
    } catch (const StillRunning &) {
        const wstring message =
            (english ? L"Timed out. Wait for the installer to finish before trying again. Recovery folder:\n"
                     : L"Время ожидания истекло. Дождитесь завершения установщика перед новой "
                       L"попыткой. Папка восстановления:\n") +
            payload.parent_path().wstring();
        if (!test)
            MessageBoxW(nullptr, message.c_str(), L"DjVu Reader", MB_OK | MB_ICONWARNING);
        return 4;
    } catch (...) {
        const wstring message =
            (english ? L"Update incomplete. Close other copies and install the package manually. Recovery "
                       L"folder:\n"
                     : L"Обновление не завершено. Закройте другие копии программы и установите "
                       L"пакет вручную. Папка восстановления:\n") +
            payload.parent_path().wstring();
        if (!test)
            MessageBoxW(nullptr, message.c_str(), L"DjVu Reader", MB_OK | MB_ICONERROR);
        return 1;
    }
}
