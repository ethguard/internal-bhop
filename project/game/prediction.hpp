#pragma once
#include "context.hpp"
#include <optional>
namespace bhop {
std::optional<float> predict_landing(const GameContext& game, std::uintptr_t pawn);
}
