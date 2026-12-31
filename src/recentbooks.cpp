#include "recentbooks.h"
#include "reader.h"

#if defined(Q_OS_MACOS)
#include <QFileOpenEvent>
#include <QGuiApplication>
#elif defined(Q_OS_WIN)
#include <windows.h>
#include <shobjidl.h>
#include <objectarray.h>
#include <propsys.h>
#include <wrl/client.h>
#include <QScopeGuard>

using Microsoft::WRL::ComPtr;

static bool rememberRemoved(IObjectArray *removed, UINT count, Reader &reader) {
    for (UINT i = 0; i < count; ++i) {
        ComPtr<IShellLinkW> link;
        if (FAILED(removed->GetAt(i, IID_PPV_ARGS(link.GetAddressOf()))))
            continue;
        wchar_t args[32768] = {};
        if (FAILED(link->GetArguments(args, 32768)))
            return false;
        const auto value = QString::fromWCharArray(args);
        if (value.size() > 2 && value.startsWith('"') && value.endsWith('"')) {
            const auto path = QDir::fromNativeSeparators(value.mid(1, value.size() - 2));
            if (QDir::isAbsolutePath(path))
                reader.hideSystemRecent(path);
        }
    }
    return true;
}

static bool appendBook(IObjectCollection *items, const QString &path) {
    ComPtr<IShellLinkW> link;
    if (FAILED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER,
                                IID_PPV_ARGS(link.GetAddressOf()))))
        return false;
    const auto exe = QDir::toNativeSeparators(QCoreApplication::applicationFilePath()).toStdWString();
    const auto args = ('"' + QDir::toNativeSeparators(path) + '"').toStdWString();
    if (FAILED(link->SetPath(exe.c_str())) || FAILED(link->SetArguments(args.c_str())) ||
        FAILED(link->SetIconLocation(exe.c_str(), 0)))
        return false;

    ComPtr<IPropertyStore> store;
    if (FAILED(link.As(&store)))
        return false;
    // System.Title (PKEY_Title), also available with the MinGW shell headers.
    constexpr PROPERTYKEY titleKey = {
        {0xf29f85e0, 0x4ff9, 0x1068, {0xab, 0x91, 0x08, 0x00, 0x2b, 0x27, 0xb3, 0xd9}}, 2};
    auto name = QFileInfo(path).fileName().toStdWString();
    PROPVARIANT title{};
    title.vt = VT_LPWSTR;
    title.pwszVal = name.data();
    return SUCCEEDED(store->SetValue(titleKey, title)) && SUCCEEDED(store->Commit()) &&
           SUCCEEDED(items->AddObject(link.Get()));
}

static bool publishJumpList(Reader &reader) {
    const HRESULT init = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    if (FAILED(init))
        return false;
    const auto apartment = qScopeGuard([] { CoUninitialize(); });
    ComPtr<ICustomDestinationList> list;
    if (FAILED(CoCreateInstance(CLSID_DestinationList, nullptr, CLSCTX_INPROC_SERVER,
                                IID_PPV_ARGS(list.GetAddressOf()))))
        return false;
    UINT capacity = 0;
    ComPtr<IObjectArray> removed;
    if (FAILED(list->BeginList(&capacity, IID_PPV_ARGS(removed.GetAddressOf()))))
        return false;
    auto abort = qScopeGuard([&list] { list->AbortList(); });
    // An empty commit must still clear our category when history was cleared or
    // publishing was disabled. Don't store shell removals for an empty list.
    auto paths = reader.recentPaths(5);
    if (!paths.isEmpty()) {
        UINT count = 0;
        if (FAILED(removed->GetCount(&count)))
            return false;
        if (count) {
            if (!rememberRemoved(removed.Get(), count, reader))
                return false;
            paths = reader.recentPaths(5);
        }
    }
    if (capacity && !paths.isEmpty()) {
        ComPtr<IObjectCollection> items;
        if (FAILED(CoCreateInstance(CLSID_EnumerableObjectCollection, nullptr, CLSCTX_INPROC_SERVER,
                                    IID_PPV_ARGS(items.GetAddressOf()))))
            return false;
        for (const auto &path : paths) {
            if (!appendBook(items.Get(), path))
                return false;
            if (--capacity == 0)
                break;
        }
        // An empty commit clears a stale category when Windows disables recent items.
        const auto result = list->AppendCategory(
            QCoreApplication::translate("Reader", "Недавние книги").toStdWString().c_str(), items.Get());
        if (FAILED(result) && result != E_ACCESSDENIED)
            return false;
    }
    if (FAILED(list->CommitList()))
        return false;
    abort.dismiss();
    return true;
}
#endif

#if defined(Q_OS_MACOS) || defined(Q_OS_WIN)
RecentBooks::RecentBooks(Reader &source) : reader(source) {
#ifdef Q_OS_MACOS
    if (QGuiApplication::platformName() == "cocoa")
        menu.setAsDockMenu();
#endif
    connect(&reader, &Reader::languageChanged, this, [this] {
#ifdef Q_OS_MACOS
        menu.clear();
        shown.clear();
#endif
        refresh();
    });
    connect(&reader, &Reader::changed, this, &RecentBooks::refresh);
    refresh();
}

void RecentBooks::refresh() {
#ifdef Q_OS_MACOS
    const auto paths = reader.recentPaths(5);
    if (paths == shown)
        return;
    menu.clear();
    if (!paths.isEmpty())
        menu.addAction(QCoreApplication::translate("Reader", "Недавние книги"))->setEnabled(false);
    for (const auto &path : paths) {
        auto label = QFileInfo(path).fileName().simplified();
        label.replace("&", "&&");
        auto action = menu.addAction(label);
        action->setMenuRole(QAction::NoRole);
        connect(action, &QAction::triggered, this, [path] {
            // Use the Finder event queue, including its modal and busy guards.
            QCoreApplication::postEvent(QCoreApplication::instance(), new QFileOpenEvent(path));
        });
    }
    shown = paths;
#else
    // Windows shares this list across processes. Consume shell removals before
    // loading a file, then publish again after a successful explicit reopen.
    publishJumpList(reader);
#endif
}
#endif
