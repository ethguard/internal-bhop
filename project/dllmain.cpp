#include <bhop/runtime.hpp>
#include <platform/handle.hpp>
#include <windows.h>

BOOL WINAPI DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        const bhop::UniqueHandle worker(
            CreateThread(nullptr, 0, bhop::initialize, module, 0, nullptr));
        if (!worker) {
            return FALSE;
        }
    }
    return TRUE;
}
