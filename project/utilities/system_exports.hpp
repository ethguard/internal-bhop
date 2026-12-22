#pragma once
#include <string>
#include <windows.h>
inline FARPROC resolve_export(const char* reference) {
    const std::string text(reference);
    const auto colon = text.find(':');
    return GetProcAddress(GetModuleHandleA(text.substr(0, colon).c_str()),
                          text.c_str() + colon + 1);
}
#define MODULE_EXPORT(text) resolve_export(text)
