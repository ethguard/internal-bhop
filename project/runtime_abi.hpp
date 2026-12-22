#pragma once
#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <utilities/proto/proto.hpp>
namespace math {
// Game vectors: x/y horizontal, z up, float components; no matrix conversion.
struct vector3 {
    float x{}, y{}, z{};
    vector3 operator+(vector3 b) const {
        return {x + b.x, y + b.y, z + b.z};
    }
    vector3 operator-(vector3 b) const {
        return {x - b.x, y - b.y, z - b.z};
    }
    vector3 operator*(float s) const {
        return {x * s, y * s, z * s};
    }
};
} // namespace math
namespace runtime_abi {
struct in_button_state {
    void* vtable;
    std::uintptr_t value;
    std::uintptr_t value_changed;
    std::uintptr_t value_scroll;
};

struct usercmd {
    void* vtable;
    std::intptr_t command_number;
    void* proto_vtable;
    void* proto_arena;
    proto::csgo_usercmd_pb csgo_user_cmd;
    in_button_state buttons;
    char pad1[0x8];
    double last_server_time;
    bool has_been_predicted;
    int flag;
    int command_type;
};

struct ray {
    math::vector3 mins;
    math::vector3 maxs;
    std::byte pad0[0x10];
    std::uint8_t type;
    std::byte pad1[0x7];
};

struct result {
    void* surface;
    std::uintptr_t hit_entity;
    void* hitbox_data;
    std::byte pad0[0x38];
    std::uint32_t contents;
    std::byte pad1[0x24];
    math::vector3 start_pos;
    math::vector3 end_pos;
    math::vector3 normal;
    math::vector3 position;
    std::byte pad2[0x4];
    float fraction;
    // Native TraceShape stores shape identifiers at 0xb0..0xb9,
    // shape type at 0xba, and the solid flag at 0xbb.
    std::byte pad3[0xb];
    bool all_solid;
    std::byte pad4[0x48];
};
static_assert(offsetof(result, normal) == 0x90);
static_assert(offsetof(result, fraction) == 0xac);
static_assert(offsetof(result, all_solid) == 0xbb);
static_assert(sizeof(result) == 0x108);

struct alignas(8) player_movement_filter {
    std::byte data[0x48]{};
};
} // namespace runtime_abi
#pragma once
#include <cstddef>
#include <cstdint>
#include <type_traits>

union cvvalue_t {
    bool i1;
    short i16;
    int i32;
    int64_t i64;
    float fl;
    double db;
    const char* sz;
};

class c_convar {
public:
    const char* m_name;        // 0x0000
    c_convar* m_next;          // 0x0008
    char _pad_01[0x10];        // 0x0010
    const char* m_description; // 0x0020
    uint32_t m_type;           // 0x28
    uint32_t m_registered;     // 0x2C
    uint64_t m_flags;          // 0x30
    char _pad_02[0x20];        // 0x38
    cvvalue_t m_value;         // 0x58
    cvvalue_t m_default_value; // 0x60

    template <typename T> T get() {
        if constexpr (std::is_same_v<T, bool>) {
            return m_value.i1;
        } else if constexpr (std::is_same_v<T, short>) {
            return m_value.i16;
        } else if constexpr (std::is_same_v<T, int>) {
            return m_value.i32;
        } else if constexpr (std::is_same_v<T, int64_t>) {
            return m_value.i64;
        } else if constexpr (std::is_same_v<T, float>) {
            return m_value.fl;
        } else {
            return T{};
        }
    }
};

namespace interfaces {

class c_engine_cvar {
public:
    struct cvar_container_t {
        c_convar* m_cvar;     // 0x000
        int16_t m_unknown;    // 0x008
        int16_t m_next_index; // 0x00A
        int32_t m_unknown2;   // 0x00C
    };

    char _pad0[0x50];              // 0x0000: 0x48 holds allocation metadata.
    cvar_container_t* m_container; // 0x0050
    std::uint16_t m_head;          // 0x0058
};
} // namespace interfaces
