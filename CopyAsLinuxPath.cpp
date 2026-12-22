#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shobjidl.h>
#include <shlwapi.h>
#include <strsafe.h>
#include <atomic>
#include <new>
#include <memory>
#include <cstring>
#include "PathConversion.h"

static const CLSID CLSID_CopyLinuxPath = {0xa53eca94,0xc1a0,0x4e9b,{0xab,0x7d,0x3c,0x02,0x6c,0x4d,0x9d,0x36}};
static std::atomic<long> g_objects{0};
static std::atomic<long> g_locks{0};

static HRESULT CopyText(const std::wstring& text) {
    const SIZE_T bytes = (text.size() + 1) * sizeof(wchar_t);
    HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (!memory) return E_OUTOFMEMORY;
    void* dest = GlobalLock(memory);
    if (!dest) { GlobalFree(memory); return E_FAIL; }
    memcpy(dest, text.c_str(), bytes);
    GlobalUnlock(memory);

    // EmptyClipboard needs a real owner window, even in the COM surrogate.
    HWND owner = CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0,
                                 HWND_MESSAGE, nullptr, nullptr, nullptr);
    if (!owner) { GlobalFree(memory); return E_FAIL; }
    bool opened = false;
    for (int i = 0; i < 6; ++i) {
        if (OpenClipboard(owner)) { opened = true; break; }
        Sleep(20);
    }
    HRESULT hr = E_FAIL;
    if (opened) {
        if (EmptyClipboard() && SetClipboardData(CF_UNICODETEXT, memory)) {
            memory = nullptr; // Ownership transferred to Windows.
            hr = S_OK;
        }
        CloseClipboard();
    }
    DestroyWindow(owner);
    if (memory) GlobalFree(memory);
    return hr;
}

struct CoTaskFree {
    void operator()(wchar_t* p) const noexcept { CoTaskMemFree(p); }
};
class CopyCommand final : public IExplorerCommand {
    std::atomic<ULONG> refs{1};
public:
    CopyCommand() { ++g_objects; }
    ~CopyCommand() { --g_objects; }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void** out) override {
        if (!out) return E_POINTER;
        *out = nullptr;
        if (iid == IID_IUnknown || iid == __uuidof(IExplorerCommand)) {
            *out = static_cast<IExplorerCommand*>(this);
            AddRef();
            return S_OK;
        }
        return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++refs; }
    ULONG STDMETHODCALLTYPE Release() override {
        ULONG n = --refs; if (!n) delete this; return n;
    }
    HRESULT STDMETHODCALLTYPE GetTitle(IShellItemArray*, LPWSTR* title) override {
        return title ? SHStrDupW(L"Copy as Linux Path", title) : E_POINTER;
    }
    HRESULT STDMETHODCALLTYPE GetIcon(IShellItemArray*, LPWSTR* icon) override {
        if (!icon) return E_POINTER;
        *icon = nullptr;
        // Same Windows resource registered for Windows.CopyAsPath.
        wchar_t location[MAX_PATH + 32]{};
        const UINT length = GetSystemDirectoryW(location, MAX_PATH);
        if (!length) return HRESULT_FROM_WIN32(GetLastError());
        if (length >= MAX_PATH) return HRESULT_FROM_WIN32(ERROR_INSUFFICIENT_BUFFER);
        const HRESULT hr = StringCchCatW(location, ARRAYSIZE(location), L"\\imageres.dll,-5302");
        return FAILED(hr) ? hr : SHStrDupW(location, icon);
    }
    HRESULT STDMETHODCALLTYPE GetToolTip(IShellItemArray*, LPWSTR* tip) override {
        return tip ? SHStrDupW(L"Copy selected paths for WSL Debian", tip) : E_POINTER;
    }
    HRESULT STDMETHODCALLTYPE GetCanonicalName(GUID* name) override {
        if (!name) return E_POINTER;
        *name = CLSID_CopyLinuxPath; return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetState(IShellItemArray*, BOOL, EXPCMDSTATE* state) override {
        if (!state) return E_POINTER;
        *state = ECS_ENABLED;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetFlags(EXPCMDFLAGS* flags) override {
        if (!flags) return E_POINTER;
        *flags = ECF_DEFAULT; return S_OK;
    }
    HRESULT STDMETHODCALLTYPE EnumSubCommands(IEnumExplorerCommand** commands) override {
        if (!commands) return E_POINTER;
        *commands = nullptr; return E_NOTIMPL;
    }
    HRESULT STDMETHODCALLTYPE Invoke(IShellItemArray* items, IBindCtx*) override {
        if (!items) return E_INVALIDARG;
        try {
            DWORD count = 0;
            HRESULT hr = items->GetCount(&count);
            if (FAILED(hr)) return hr;
            if (!count) return E_INVALIDARG;
            std::wstring text;
            for (DWORD i = 0; i < count; ++i) {
                IShellItem* item = nullptr;
                hr = items->GetItemAt(i, &item);
                if (FAILED(hr)) return hr;
                PWSTR raw = nullptr;
                hr = item->GetDisplayName(SIGDN_FILESYSPATH, &raw);
                item->Release();
                std::unique_ptr<wchar_t, CoTaskFree> path(raw);
                if (FAILED(hr)) return hr;
                std::wstring converted;
                if (!raw || !ConvertLinuxPath(raw, converted)) {
                    MessageBoxW(nullptr, L"Selection includes a path outside local Windows drives or WSL Debian. Clipboard unchanged.",
                                L"Copy as Linux Path", MB_OK | MB_ICONWARNING);
                    return HRESULT_FROM_WIN32(ERROR_NOT_SUPPORTED);
                }
                if (i) text += L"\r\n";
                text += converted;
            }
            hr = CopyText(text);
            if (FAILED(hr))
                MessageBoxW(nullptr, L"Could not copy paths. Try again.", L"Copy as Linux Path", MB_OK | MB_ICONWARNING);
            return hr;
        } catch (const std::bad_alloc&) { return E_OUTOFMEMORY; }
          catch (...) { return E_FAIL; }
    }
};
class Factory final : public IClassFactory {
    std::atomic<ULONG> refs{1};
public:
    Factory() { ++g_objects; }
    ~Factory() { --g_objects; }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void** out) override {
        if (!out) return E_POINTER;
        *out = nullptr;
        if (iid == IID_IUnknown || iid == IID_IClassFactory) {
            *out = static_cast<IClassFactory*>(this); AddRef(); return S_OK;
        }
        return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++refs; }
    ULONG STDMETHODCALLTYPE Release() override {
        ULONG n = --refs; if (!n) delete this; return n;
    }
    HRESULT STDMETHODCALLTYPE CreateInstance(IUnknown* outer, REFIID iid, void** out) override {
        if (!out) return E_POINTER;
        *out = nullptr;
        if (outer) return CLASS_E_NOAGGREGATION;
        auto* obj = new(std::nothrow) CopyCommand;
        if (!obj) return E_OUTOFMEMORY;
        HRESULT hr = obj->QueryInterface(iid, out);
        obj->Release(); return hr;
    }
    HRESULT STDMETHODCALLTYPE LockServer(BOOL lock) override {
        if (lock) ++g_locks; else --g_locks;
        return S_OK;
    }
};
STDAPI DllGetClassObject(REFCLSID clsid, REFIID iid, void** out) {
    if (!out) return E_POINTER;
    *out = nullptr;
    if (clsid != CLSID_CopyLinuxPath) return CLASS_E_CLASSNOTAVAILABLE;
    auto* obj = new(std::nothrow) Factory;
    if (!obj) return E_OUTOFMEMORY;
    HRESULT hr = obj->QueryInterface(iid, out);
    obj->Release(); return hr;
}
STDAPI DllCanUnloadNow() {
    return g_objects.load() == 0 && g_locks.load() == 0 ? S_OK : S_FALSE;
}


