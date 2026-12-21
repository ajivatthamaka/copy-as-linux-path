#include "PathConversion.h"
#include <iostream>
int main() {
    struct Case { const wchar_t* input; const wchar_t* expected; };
    Case cases[] = {
      {LR"(C:\Users\longf\Documents)", L"/mnt/c/Users/longf/Documents"},
      {LR"(D:\My Projects\demo)", L"/mnt/d/My Projects/demo"},
      {LR"(\\wsl$\Debian\home\ajiva)", L"/home/ajiva"},
      {LR"(\\wsl.localhost\Debian\home\ajiva\projects)", L"/home/ajiva/projects"},
      {LR"(\\wsl.localhost\DEBIAN)", L"/"},
      {LR"(\\?\C:\long\file)", L"/mnt/c/long/file"},
      {LR"(\\?\UNC\wsl$\Debian\home)", L"/home"},
      {LR"(C:\)", L"/mnt/c/"},
      {L"C:\\\u0110\u1EC1 t\u00E0i\\a.txt", L"/mnt/c/\u0110\u1EC1 t\u00E0i/a.txt"},
      {LR"(\\wsl$\Ubuntu\home)", nullptr},
      {LR"(\\wsl$\DebianOther\home)", nullptr},
      {LR"(\\server\share\file)", nullptr},
      {LR"(C:relative)", nullptr},
      {L"", nullptr},
    };
    for (const auto& c : cases) {
        std::wstring output;
        bool ok = ConvertLinuxPath(c.input, output);
        if (ok != (c.expected != nullptr) || (ok && output != c.expected)) {
            std::wcerr << L"Failed: " << c.input << L"\n"; return 1;
        }
    }
    std::cout << "14 path conversion tests passed.\n";
    return 0;
}

