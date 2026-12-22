#pragma once
#include "landing.hpp"
#include <cstdint>
namespace bhop {
class JumpState {
    std::uintptr_t pawn{};
    std::uint32_t sequence{};
    bool valid{};
    JumpPlan plan{};

public:
    void reset() {
        valid = false;
    }
    template <class Predict>
    JumpPlan for_plan(std::uintptr_t player, std::uint32_t number, bool on_ground,
                      Predict predict) {
        if (!valid || player != pawn || number != sequence) {
            pawn = player;
            sequence = number;
            valid = true;
            plan = {on_ground, false, 1.0f / 64.0f};
            if (!on_ground) {
                if (auto landing = predict()) {
                    plan = {true, true, *landing};
                }
            }
        }
        return plan;
    }
};
} // namespace bhop
