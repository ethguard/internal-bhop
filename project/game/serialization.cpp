#include "serialization.hpp"
#include <build_profile.hpp>
#include <cstring>
#include <platform/memory.hpp>
#include <span>
#include <utilities/proto/crc_string_view.hpp>
namespace bhop {
bool serialize_command(std::uintptr_t client, proto::base_usercmd_pb* base) {
    if (!base) {
        return false;
    }

    const auto btns = base->buttons_pb();
    const auto va = base->viewangles();

    std::uint8_t buf[64]{};
    std::uint8_t btn_size{0};

    auto p = buf;

    auto bs1 = btns ? btns->buttonstate1() : 0;
    auto bs2 = btns ? btns->buttonstate2() : 0;
    auto bs3 = btns ? btns->buttonstate3() : 0;

    if (bs1) {
        btn_size += 9;
    }
    if (bs2) {
        btn_size += 9;
    }
    if (bs3) {
        btn_size += 9;
    }

    if (btn_size > 0) {
        *p++ = 0x1a;
        *p++ = btn_size;

        if (bs1) {
            *p++ = 0x09;
            std::memcpy(p, &bs1, 8);
            p += 8;
        }
        if (bs2) {
            *p++ = 0x11;
            std::memcpy(p, &bs2, 8);
            p += 8;
        }
        if (bs3) {
            *p++ = 0x19;
            std::memcpy(p, &bs3, 8);
            p += 8;
        }
    }

    auto pitch = va ? va->x() : 0.0f;
    auto yaw = va ? va->y() : 0.0f;
    auto roll = va ? va->z() : 0.0f;

    std::uint8_t va_size{0};
    if (pitch != 0.0f) {
        va_size += 5;
    }
    if (yaw != 0.0f) {
        va_size += 5;
    }
    if (roll != 0.0f) {
        va_size += 5;
    }

    if (va_size > 0) {
        *p++ = 0x22;
        *p++ = va_size;

        if (pitch != 0.0f) {
            *p++ = 0x0d;
            std::memcpy(p, &pitch, 4);
            p += 4;
        }
        if (yaw != 0.0f) {
            *p++ = 0x15;
            std::memcpy(p, &yaw, 4);
            p += 4;
        }
        if (roll != 0.0f) {
            *p++ = 0x1d;
            std::memcpy(p, &roll, 4);
            p += 4;
        }
    }

    auto total = static_cast<int>(p - buf);

    base->m_has_bits.set(0x1u);

    auto raw_msg = reinterpret_cast<std::uintptr_t>(base) - proto::message_impl_offset;
    auto arena_raw = memory::read<std::uintptr_t>(raw_msg + 0x08);
    auto arena = arena_raw & ~0x3ull;

    if (arena_raw & 1) {
        arena = memory::read<std::uintptr_t>(arena);
    }

    const auto msg = game_abi::borrow_crc_string(std::span<const std::uint8_t>{buf},
                                                 static_cast<std::size_t>(total));
    if (!msg.data) {
        return false;
    }
    memory::call<void>(client + build_profile::serialize_move_crc, &base->m_move_crc, &msg, arena);

    return true;
}

} // namespace bhop
