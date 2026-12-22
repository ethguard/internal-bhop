#pragma once
#include "proto.hpp"

namespace proto {
// A base message can exist without its optional nested messages while a map
// loads or an idle command is built. Do not start editing such a command.
inline bool movement_command_ready(const csgo_usercmd_pb& command) {
    if (!command.has_base()) {
        return false;
    }
    const auto base = command.base();
    if (!base || !base->buttons_pb() || !base->viewangles()) {
        return false;
    }
    const auto& moves = base->subtick_moves();
    return moves.m_current_size >= 0 && moves.m_current_size <= 128 &&
           moves.m_current_size <= moves.m_total_size &&
           (!moves.m_current_size ||
            (moves.m_rep && moves.m_current_size <= moves.m_rep->allocated_size));
}
inline bool write_button_state(base_usercmd_pb* base, std::uint64_t held, std::uint64_t changed,
                               std::uint64_t scroll) {
    if (!base || !base->m_buttons_pb) {
        return false;
    }
    const auto buttons = base->mutable_buttons_pb();
    if (!buttons) {
        return false;
    }
    buttons->set_buttonstate1(held);
    buttons->set_buttonstate2(changed);
    buttons->set_buttonstate3(scroll);
    return true;
}
} // namespace proto
