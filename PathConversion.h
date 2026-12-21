#pragma once
#include <string>
#include <string_view>
#include <cwctype>

// Debian with standard WSL automount root. Other distros and network shares
// are rejected rather than returning a misleading Linux path.
inline bool ConvertLinuxPath(std::wstring_view input, std::wstring& result) {
    std::wstring p(input);
    for (auto& c : p) if (c == L'\\') c = L'/';
    auto starts = [&](std::wstring_view prefix) {
        if (p.size() < prefix.size()) return false;
        for (size_t i = 0; i < prefix.size(); ++i)
            if (std::towlower(p[i]) != std::towlower(prefix[i])) return false;
        return true;
    };
    if (starts(L"//?/UNC/")) p = L"//" + p.substr(8);
    else if (starts(L"//?/")) p.erase(0, 4);
    for (auto prefix : {std::wstring_view(L"//wsl$/Debian"),
                        std::wstring_view(L"//wsl.localhost/Debian")}) {
        if (starts(prefix) && (p.size() == prefix.size() || p[prefix.size()] == L'/')) {
            result = p.size() == prefix.size() ? L"/" : p.substr(prefix.size());
            return true;
        }
    }
    if (p.size() >= 3 && p[1] == L':' && p[2] == L'/' &&
        ((p[0] >= L'A' && p[0] <= L'Z') || (p[0] >= L'a' && p[0] <= L'z'))) {
        result = L"/mnt/";
        result += static_cast<wchar_t>(std::towlower(p[0]));
        result += p.substr(2);
        return true;
    }
    return false;
}

