#pragma once
#include <windows.h>

static __inline WCHAR LowerAscii(WCHAR c) {
    return c >= L'A' && c <= L'Z' ? (WCHAR)(c + (L'a' - L'A')) : c;
}
static __inline BOOL StartsWith(PCWSTR text, PCWSTR prefix) {
    while (*prefix) {
        if (!*text || LowerAscii(*text++) != LowerAscii(*prefix++)) return FALSE;
    }
    return TRUE;
}
static __inline void CopyString(PWSTR dest, PCWSTR src) {
    while ((*dest++ = *src++) != 0) {}
}
static __inline void FreePath(PWSTR p) {
    if (p) HeapFree(GetProcessHeap(), 0, p);
}
static __inline HRESULT ConvertLinuxPath(PCWSTR input, PWSTR* out) {
    SIZE_T n;
    PWSTR normalized, p, result, dest;
    PCWSTR prefix = NULL, suffix;
    SIZE_T i;
    *out = NULL;
    if (!input) return E_INVALIDARG;
    n = (SIZE_T)lstrlenW(input);
    if (n > 32767) return HRESULT_FROM_WIN32(ERROR_FILENAME_EXCED_RANGE);
    normalized = (PWSTR)HeapAlloc(GetProcessHeap(), 0, (n + 1) * sizeof(WCHAR));
    if (!normalized) return E_OUTOFMEMORY;
    for (i = 0; i < n; ++i) normalized[i] = input[i] == L'\\' ? L'/' : input[i];
    normalized[n] = 0;
    p = normalized;
    if (StartsWith(p, L"//?/UNC/")) { p += 6; p[0] = p[1] = L'/'; }
    else if (StartsWith(p, L"//?/")) p += 4;
    if (StartsWith(p, L"//wsl$/Debian")) prefix = L"//wsl$/Debian";
    else if (StartsWith(p, L"//wsl.localhost/Debian")) prefix = L"//wsl.localhost/Debian";
    if (prefix) {
        suffix = p + lstrlenW(prefix);
        if (*suffix && *suffix != L'/') { FreePath(normalized); return HRESULT_FROM_WIN32(ERROR_NOT_SUPPORTED); }
    } else if (lstrlenW(p) >= 3 && LowerAscii(p[0]) >= L'a' && LowerAscii(p[0]) <= L'z' && p[1] == L':' && p[2] == L'/') {
        suffix = p + 2;
    } else { FreePath(normalized); return HRESULT_FROM_WIN32(ERROR_NOT_SUPPORTED); }
    result = (PWSTR)HeapAlloc(GetProcessHeap(), 0, (n + 8) * sizeof(WCHAR));
    if (!result) { FreePath(normalized); return E_OUTOFMEMORY; }
    if (prefix) CopyString(result, *suffix ? suffix : L"/");
    else {
        CopyString(result, L"/mnt/");
        dest = result + 5;
        *dest++ = LowerAscii(p[0]);
        CopyString(dest, suffix);
    }
    FreePath(normalized);
    *out = result;
    return S_OK;
}
