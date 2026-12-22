#pragma once
#include "proto.hpp"
#include <cmath>

namespace proto {

[[nodiscard]] inline bool has_analog_movement(const subtick_move_step& step) {
    return ((step.m_has_bits.bits[0] & 0x8u) && step.m_analog_forward_delta != 0.0f) ||
           ((step.m_has_bits.bits[0] & 0x10u) && step.m_analog_left_delta != 0.0f);
}

inline void reset_movement_step(subtick_move_step& step) {
    step = {};
}

inline void sort_movement_steps(base_usercmd_pb& base) {
    auto* moves = base.mutable_subtick_moves();
    if (!moves || !moves->m_rep || moves->m_current_size < 2) {
        return;
    }
    const auto event_time = [](const subtick_move_step* step) {
        return step && std::isfinite(step->when()) ? step->when() : 1.0f;
    };
    // Sort only active message pointers, stably and without allocating.
    for (int i = 1; i < moves->m_current_size; ++i) {
        auto* message = moves->m_rep->elements[i];
        const auto when = event_time(base.mutable_subtick_moves(i));
        int position = i;
        while (position > 0 && event_time(base.mutable_subtick_moves(position - 1)) > when) {
            moves->m_rep->elements[position] = moves->m_rep->elements[position - 1];
            --position;
        }
        moves->m_rep->elements[position] = message;
    }
}

inline void replace_analog_movement(base_usercmd_pb& base, float forward, float left) {
    for (int i = 0; i < base.subtick_moves_size(); ++i) {
        if (auto* step = base.mutable_subtick_moves(i)) {
            step->set_analog_forward_delta(0.0f);
            step->set_analog_left_delta(0.0f);
        }
    }
    base.set_forwardmove(forward);
    base.set_leftmove(left);
}

} // namespace proto
