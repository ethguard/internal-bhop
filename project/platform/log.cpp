#include "log.hpp"
#include "handle.hpp"
#include <cstring>
#include <mutex>
#include <string>
#include <windows.h>
namespace bhop {
std::mutex log_mutex;
void note(const char* message) {
    OutputDebugStringA("[Inject-Bhop-Internal] ");
    OutputDebugStringA(message);
    OutputDebugStringA("\n");
    const std::lock_guard lock(log_mutex);
    wchar_t path[32768]{};
    const auto n = GetTempPathW(32768, path);
    if (!n || n >= 32768) {
        return;
    }
    const auto file_path = std::wstring(path) + L"Inject-Bhop-Internal.log";
    const UniqueHandle file(CreateFileW(file_path.c_str(), FILE_APPEND_DATA,
                                        FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS,
                                        FILE_ATTRIBUTE_NORMAL, nullptr));
    if (!file) {
        return;
    }
    DWORD written{};
    WriteFile(file.get(), message, static_cast<DWORD>(std::strlen(message)), &written, nullptr);
    WriteFile(file.get(), "\r\n", 2, &written, nullptr);
}

void StatusLog::publish(std::string_view message) {
    if (previous_ == message) {
        return;
    }
    previous_ = message;
    const std::string text(message);
    note(text.c_str());
}
} // namespace bhop
