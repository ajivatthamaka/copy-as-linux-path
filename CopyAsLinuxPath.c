#define WIN32_LEAN_AND_MEAN
#define CINTERFACE
#define COBJMACROS
#include <windows.h>
#include <shobjidl.h>
#include <shlwapi.h>
#include "PathConversion.h"

static const CLSID CommandId = {0xa53eca94,0xc1a0,0x4e9b,{0xab,0x7d,0x3c,0x02,0x6c,0x4d,0x9d,0x36}};
static volatile LONG objects, locks;
typedef struct { IExplorerCommand iface; volatile LONG refs; } Command;
typedef struct { IClassFactory iface; volatile LONG refs; } Factory;

static BOOL SameGuid(REFGUID a, REFGUID b) {
    unsigned i;
    if (a->Data1 != b->Data1 || a->Data2 != b->Data2 || a->Data3 != b->Data3) return FALSE;
    for (i = 0; i < 8; ++i) if (a->Data4[i] != b->Data4[i]) return FALSE;
    return TRUE;
}
static HRESULT CopyText(PCWSTR text) {
    SIZE_T bytes = ((SIZE_T)lstrlenW(text) + 1) * sizeof(WCHAR);
    HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, bytes);
    PWSTR dest;
    HWND owner;
    HRESULT hr = E_FAIL;
    int i;
    if (!memory) return E_OUTOFMEMORY;
    dest = (PWSTR)GlobalLock(memory);
    if (!dest) { GlobalFree(memory); return E_FAIL; }
    CopyString(dest, text);
    GlobalUnlock(memory);
    owner = CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, NULL, NULL, NULL);
    if (!owner) { GlobalFree(memory); return E_FAIL; }
    for (i = 0; i < 6; ++i) {
        if (OpenClipboard(owner)) {
            if (EmptyClipboard() && SetClipboardData(CF_UNICODETEXT, memory)) {
                memory = NULL;
                hr = S_OK;
            }
            CloseClipboard();
            break;
        }
        Sleep(20);
    }
    DestroyWindow(owner);
    if (memory) GlobalFree(memory);
    return hr;
}
static ULONG STDMETHODCALLTYPE CommandAddRef(IExplorerCommand* self) {
    return (ULONG)InterlockedIncrement(&((Command*)self)->refs);
}
static ULONG STDMETHODCALLTYPE CommandRelease(IExplorerCommand* self) {
    ULONG n = (ULONG)InterlockedDecrement(&((Command*)self)->refs);
    if (!n) { HeapFree(GetProcessHeap(), 0, self); InterlockedDecrement(&objects); }
    return n;
}
static HRESULT STDMETHODCALLTYPE CommandQuery(IExplorerCommand* self, REFIID iid, void** out) {
    if (!out) return E_POINTER;
    *out = NULL;
    if (!SameGuid(iid, &IID_IUnknown) && !SameGuid(iid, &IID_IExplorerCommand)) return E_NOINTERFACE;
    *out = self;
    CommandAddRef(self);
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE Title(IExplorerCommand* self, IShellItemArray* items, LPWSTR* out) {
    UNREFERENCED_PARAMETER(self); UNREFERENCED_PARAMETER(items);
    return out ? SHStrDupW(L"Copy as Linux Path", out) : E_POINTER;
}
static HRESULT STDMETHODCALLTYPE Icon(IExplorerCommand* self, IShellItemArray* items, LPWSTR* out) {
    PWSTR location;
    UINT length;
    HRESULT hr;
    UNREFERENCED_PARAMETER(self); UNREFERENCED_PARAMETER(items);
    if (!out) return E_POINTER;
    *out = NULL;
    location = (PWSTR)HeapAlloc(GetProcessHeap(), 0, (MAX_PATH + 32) * sizeof(WCHAR));
    if (!location) return E_OUTOFMEMORY;
    length = GetSystemDirectoryW(location, MAX_PATH);
    if (!length) hr = HRESULT_FROM_WIN32(GetLastError());
    else if (length >= MAX_PATH) hr = HRESULT_FROM_WIN32(ERROR_INSUFFICIENT_BUFFER);
    else { CopyString(location + length, L"\\imageres.dll,-5302"); hr = SHStrDupW(location, out); }
    FreePath(location);
    return hr;
}
static HRESULT STDMETHODCALLTYPE Tip(IExplorerCommand* self, IShellItemArray* items, LPWSTR* out) {
    UNREFERENCED_PARAMETER(self); UNREFERENCED_PARAMETER(items);
    return out ? SHStrDupW(L"Copy selected paths for WSL Debian", out) : E_POINTER;
}
static HRESULT STDMETHODCALLTYPE Canonical(IExplorerCommand* self, GUID* name) {
    UNREFERENCED_PARAMETER(self);
    if (!name) return E_POINTER;
    *name = CommandId; return S_OK;
}
static HRESULT STDMETHODCALLTYPE State(IExplorerCommand* self, IShellItemArray* items, BOOL slow, EXPCMDSTATE* out) {
    UNREFERENCED_PARAMETER(self); UNREFERENCED_PARAMETER(items); UNREFERENCED_PARAMETER(slow);
    if (!out) return E_POINTER;
    *out = ECS_ENABLED; return S_OK;
}
static HRESULT STDMETHODCALLTYPE Invoke(IExplorerCommand* self, IShellItemArray* items, IBindCtx* ctx) {
    DWORD count = 0, i;
    SIZE_T total = 0, len, next;
    PWSTR text = NULL;
    HRESULT hr;
    UNREFERENCED_PARAMETER(self); UNREFERENCED_PARAMETER(ctx);
    if (!items) return E_INVALIDARG;
    hr = IShellItemArray_GetCount(items, &count);
    if (FAILED(hr)) return hr;
    if (!count) return E_INVALIDARG;
    for (i = 0; i < count; ++i) {
        IShellItem* item = NULL;
        PWSTR raw = NULL, converted = NULL, grown;
        hr = IShellItemArray_GetItemAt(items, i, &item);
        if (FAILED(hr)) break;
        hr = IShellItem_GetDisplayName(item, SIGDN_FILESYSPATH, &raw);
        IShellItem_Release(item);
        if (SUCCEEDED(hr)) hr = ConvertLinuxPath(raw, &converted);
        CoTaskMemFree(raw);
        if (FAILED(hr)) {
            if (hr == HRESULT_FROM_WIN32(ERROR_NOT_SUPPORTED))
                MessageBoxW(NULL, L"Selection includes an unsupported path. Clipboard unchanged.", L"Copy as Linux Path", MB_OK | MB_ICONWARNING);
            break;
        }
        len = (SIZE_T)lstrlenW(converted);
        next = total + (i ? 2 : 0) + len;
        // Clipboard text length must fit lstrlenW and arithmetic.
        if (next > 0x7ffffffe) { FreePath(converted); hr = E_OUTOFMEMORY; break; }
        grown = (PWSTR)(text ? HeapReAlloc(GetProcessHeap(), 0, text, (next + 1) * sizeof(WCHAR))
                             : HeapAlloc(GetProcessHeap(), 0, (next + 1) * sizeof(WCHAR)));
        if (!grown) { FreePath(converted); hr = E_OUTOFMEMORY; break; }
        text = grown;
        if (i) { text[total++] = L'\r'; text[total++] = L'\n'; }
        CopyString(text + total, converted);
        total = next;
        FreePath(converted);
    }
    if (SUCCEEDED(hr) && text) {
        hr = CopyText(text);
        if (FAILED(hr)) MessageBoxW(NULL, L"Could not copy paths. Try again.", L"Copy as Linux Path", MB_OK | MB_ICONWARNING);
    }
    FreePath(text);
    return hr;
}
static HRESULT STDMETHODCALLTYPE Flags(IExplorerCommand* self, EXPCMDFLAGS* out) {
    UNREFERENCED_PARAMETER(self);
    if (!out) return E_POINTER;
    *out = ECF_DEFAULT; return S_OK;
}
static HRESULT STDMETHODCALLTYPE EnumCommands(IExplorerCommand* self, IEnumExplorerCommand** out) {
    UNREFERENCED_PARAMETER(self);
    if (!out) return E_POINTER;
    *out = NULL; return E_NOTIMPL;
}
static IExplorerCommandVtbl commandVtbl = {
    CommandQuery, CommandAddRef, CommandRelease, Title, Icon, Tip, Canonical, State, Invoke, Flags, EnumCommands
};
static ULONG STDMETHODCALLTYPE FactoryAddRef(IClassFactory* self) {
    return (ULONG)InterlockedIncrement(&((Factory*)self)->refs);
}
static ULONG STDMETHODCALLTYPE FactoryRelease(IClassFactory* self) {
    ULONG n = (ULONG)InterlockedDecrement(&((Factory*)self)->refs);
    if (!n) { HeapFree(GetProcessHeap(), 0, self); InterlockedDecrement(&objects); }
    return n;
}
static HRESULT STDMETHODCALLTYPE FactoryQuery(IClassFactory* self, REFIID iid, void** out) {
    if (!out) return E_POINTER;
    *out = NULL;
    if (!SameGuid(iid, &IID_IUnknown) && !SameGuid(iid, &IID_IClassFactory)) return E_NOINTERFACE;
    *out = self; FactoryAddRef(self); return S_OK;
}
static HRESULT STDMETHODCALLTYPE Create(IClassFactory* self, IUnknown* outer, REFIID iid, void** out) {
    Command* command;
    HRESULT hr;
    UNREFERENCED_PARAMETER(self);
    if (!out) return E_POINTER;
    *out = NULL;
    if (outer) return CLASS_E_NOAGGREGATION;
    command = (Command*)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(Command));
    if (!command) return E_OUTOFMEMORY;
    command->iface.lpVtbl = &commandVtbl;
    command->refs = 1; InterlockedIncrement(&objects);
    hr = CommandQuery(&command->iface, iid, out);
    CommandRelease(&command->iface);
    return hr;
}
static HRESULT STDMETHODCALLTYPE Lock(IClassFactory* self, BOOL lock) {
    UNREFERENCED_PARAMETER(self);
    if (lock) InterlockedIncrement(&locks); else InterlockedDecrement(&locks);
    return S_OK;
}
static IClassFactoryVtbl factoryVtbl = {
    FactoryQuery, FactoryAddRef, FactoryRelease, Create, Lock
};
STDAPI DllGetClassObject(REFCLSID clsid, REFIID iid, void** out) {
    Factory* factory;
    HRESULT hr;
    if (!out) return E_POINTER;
    *out = NULL;
    if (!SameGuid(clsid, &CommandId)) return CLASS_E_CLASSNOTAVAILABLE;
    factory = (Factory*)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(Factory));
    if (!factory) return E_OUTOFMEMORY;
    factory->iface.lpVtbl = &factoryVtbl;
    factory->refs = 1; InterlockedIncrement(&objects);
    hr = FactoryQuery(&factory->iface, iid, out);
    FactoryRelease(&factory->iface);
    return hr;
}
STDAPI DllCanUnloadNow(void) {
    return InterlockedCompareExchange(&objects, 0, 0) == 0 && InterlockedCompareExchange(&locks, 0, 0) == 0 ? S_OK : S_FALSE;
}
BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID reserved) {
    UNREFERENCED_PARAMETER(instance); UNREFERENCED_PARAMETER(reason); UNREFERENCED_PARAMETER(reserved);
    return TRUE;
}
