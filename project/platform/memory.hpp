#pragma once
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <type_traits>
#include <windows.h>

namespace bhop::memory {
inline bool try_copy(std::uintptr_t address, void* output, std::size_t size) {
    SIZE_T copied{};
    return address >= 0x10000 && output && size &&
           ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<void*>(address), output, size,
                             &copied) &&
           copied == size;
}
template <class T> T read(std::uintptr_t address) {
    static_assert(std::is_trivially_copyable_v<T>);
    T value{};
    if (!try_copy(address, &value, sizeof(value))) {
        throw std::runtime_error("Incomplete memory read");
    }
    return value;
}
template <class T, class... Args> T call(std::uintptr_t address, Args... args) {
    return reinterpret_cast<T (*)(Args...)>(address)(args...);
}
template <class T> bool read_field(std::uintptr_t object, int offset, T& value) {
    return object && offset > 0 && offset <= 0x10000 &&
           try_copy(object + offset, &value, sizeof(value));
}
} // namespace bhop::memory
