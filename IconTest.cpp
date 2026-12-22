#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shobjidl.h>
#include <iostream>
#include <string>

int main() {
    const CLSID clsid = {0xa53eca94,0xc1a0,0x4e9b,{0xab,0x7d,0x3c,0x02,0x6c,0x4d,0x9d,0x36}};
    HMODULE dll = LoadLibraryW(L".\\CopyAsLinuxPath.dll");
    if (!dll) { std::cerr << "LoadLibrary failed\n"; return 1; }
    using GetFactory = HRESULT (WINAPI*)(REFCLSID, REFIID, void**);
    auto getFactory = reinterpret_cast<GetFactory>(GetProcAddress(dll, "DllGetClassObject"));
    IClassFactory* factory = nullptr;
    IExplorerCommand* command = nullptr;
    PWSTR icon = nullptr;
    HRESULT hr = getFactory ? getFactory(clsid, IID_IClassFactory, reinterpret_cast<void**>(&factory)) : E_FAIL;
    if (SUCCEEDED(hr)) hr = factory->CreateInstance(nullptr, __uuidof(IExplorerCommand), reinterpret_cast<void**>(&command));
    if (SUCCEEDED(hr)) hr = command->GetIcon(nullptr, &icon);
    wchar_t directory[MAX_PATH]{};
    const UINT n = GetSystemDirectoryW(directory, MAX_PATH);
    const std::wstring expected = std::wstring(directory) + L"\\imageres.dll,-5302";
    bool ok = SUCCEEDED(hr) && n > 0 && n < MAX_PATH && icon && expected == icon;
    if (icon) { std::wcout << L"Icon: " << icon << L"\n"; CoTaskMemFree(icon); }
    if (command) command->Release();
    if (factory) factory->Release();
    FreeLibrary(dll);
    std::cout << (ok ? "COM icon test passed.\n" : "COM icon test failed.\n");
    return ok ? 0 : 1;
}
