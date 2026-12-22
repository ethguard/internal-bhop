#pragma once
#include <cstddef>
#include <cstdint>
#include <span>

namespace game_abi {
// Borrowed, synchronous ArenaStringPtr source view. Layout is inherited from
// Inject-Latest-Source and rechecked for the client recorded in build_profile.hpp.
struct crc_string_view {
    const char* data{};
    std::uint64_t reserved{};
    std::uint64_t size{};
    std::uint64_t capacity{};
};
static_assert(sizeof(crc_string_view) == 0x20);
static_assert(offsetof(crc_string_view, size) == 0x10);
static_assert(offsetof(crc_string_view, capacity) == 0x18);

inline crc_string_view borrow_crc_string(std::span<const std::uint8_t> storage,
                                         std::size_t length) {
    if (storage.size() < 17 || length >= storage.size()) {
        return {};
    }
    return {reinterpret_cast<const char*>(storage.data()), 0, length, storage.size() - 1};
}
} // namespace game_abi
