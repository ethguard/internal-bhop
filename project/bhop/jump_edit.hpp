#pragma once

#include "landing.hpp"
#include <cmath>
#include <cstdint>
#include <utilities/proto/command_state.hpp>
#include <utilities/proto/movement_steps.hpp>

namespace bhop {
inline constexpr std::uint64_t jump_button = 2;

template <class Buttons, class Allocate>
bool apply_jump(const JumpPlan& plan, Buttons& buttons, proto::base_usercmd_pb& base,
                Allocate allocate) {
    auto* moves = base.mutable_subtick_moves();
    if (!base.buttons_pb() || !moves || moves->m_current_size < 0 || moves->m_current_size > 128 ||
        moves->m_current_size > moves->m_total_size ||
        (moves->m_current_size &&
         (!moves->m_rep || moves->m_current_size > moves->m_rep->allocated_size)) ||
        (plan.press && (!std::isfinite(plan.when) || plan.when < 0 || plan.when >= 1))) {
        return false;
    }

    const int original_size = moves->m_current_size;
    auto reserve = [&](bool down, float when) {
        for (int i = 0; i < original_size; ++i) {
            auto* step = base.mutable_subtick_moves(i);
            if (step && step->button() == jump_button && step->pressed() == down &&
                step->when() == when && step->analog_forward_delta() == 0 &&
                step->analog_left_delta() == 0 && step->pitch_delta() == 0 &&
                step->yaw_delta() == 0) {
                return step;
            }
        }
        return allocate(moves);
    };

    // Reserve both messages before changing the command's existing button events.
    auto* release = reserve(false, 0);
    auto* press = plan.press ? reserve(true, plan.when) : nullptr;
    if (!release || (plan.press && !press)) {
        moves->m_current_size = original_size;
        return false;
    }

    for (int i = 0; i < original_size; ++i) {
        if (auto* step = base.mutable_subtick_moves(i); step && (step->button() & jump_button)) {
            step->set_button(step->button() & ~jump_button);
        }
    }
    release->set_button(jump_button);
    release->set_pressed(false);
    release->set_when(0);
    if (press) {
        press->set_button(jump_button);
        press->set_pressed(true);
        press->set_when(plan.when);
    }

    buttons.value = plan.press ? buttons.value | jump_button : buttons.value & ~jump_button;
    buttons.value_changed |= jump_button;
    buttons.value_scroll &= ~jump_button;
    proto::write_button_state(&base, buttons.value, buttons.value_changed, buttons.value_scroll);
    proto::sort_movement_steps(base);
    return true;
}
} // namespace bhop
