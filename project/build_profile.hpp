#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
// Every client address here is an RVA from port/bhop-current-verification.json.
// Client identity: SHA-256 edbc26e5cc465fd161cd5cd6f83c2ad2e6b549adc82b198431d2df671108c1df.
// ABI layouts in proto.hpp, runtime_abi.hpp and crc_string_view.hpp are inherited
// from Inject-Latest-Source; runtime use is gated by this exact client identity.
namespace build_profile {
inline constexpr std::size_t image_size = 0x2996000, file_size = 39175832;
inline constexpr std::array<unsigned char, 32> sha256{
    237, 188, 38, 229, 204, 70, 95, 209, 97, 205, 92,  214, 248, 60, 42,  210,
    230, 181, 73, 173, 200, 43, 25, 132, 49, 210, 223, 103, 17,  8,  193, 223};

inline constexpr std::uintptr_t create_move = 0xb605b0;
inline constexpr std::uintptr_t entity_list = 0x23b46c8;
inline constexpr std::uintptr_t local_player_controller = 0x2536300;
inline constexpr std::uintptr_t get_usercmd_base = 0x944840;
inline constexpr std::uintptr_t get_usercmd = 0x9447b0;
inline constexpr std::uintptr_t serialize_move_crc = 0x12354f0;
inline constexpr std::uintptr_t trace_ray = 0xa19830;
inline constexpr std::uintptr_t trace_filter_set_collision = 0x8bdac0;
inline constexpr std::uintptr_t subtick_move_alloc = 0x4f8d00;
inline constexpr std::uintptr_t utl_vector_push = 0x1235a40;
inline constexpr std::uintptr_t game_trace_manager_storage = 0x2221b10;

// Object/schema offsets and virtual indices inherited from the selected source.
inline constexpr int schema_scope_slot = 13, schema_class_slot = 2;
inline constexpr int schema_fields = 0x30, schema_count = 0x24, schema_stride = 0x20,
                     schema_offset = 0x10;
inline constexpr int command_sequence = 0x5910, entity_pages = 0x10, entity_stride = 112,
                     entity_serial = 0x10;
inline constexpr std::uint8_t ladder = 9, noclip = 7;
} // namespace build_profile
