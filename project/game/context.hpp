#pragma once
#include <cstdint>
#include <runtime_abi.hpp>
namespace bhop {
struct PlayerFields {
    int handle{}, health{}, life{}, flags{}, move{};
};
struct GameContext {
    std::uintptr_t client{}, schema{};
    c_convar* gravity_cvar{};
    c_convar* floor_cvar{};
    c_convar* auto_cvar{};
    PlayerFields fields;
};
} // namespace bhop
