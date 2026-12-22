#pragma once
#include "jump_state.hpp"
#include <atomic>
#include <cstdint>
#include <game/context.hpp>
#include <platform/log.hpp>
#include <utilities/hooking/hooking.hpp>
namespace bhop {
struct Runtime {
    GameContext game;
    JumpState commands;
    hooking::jmp callback;
    std::atomic_bool stopped{};
    StatusLog status;
};
void process_command(Runtime& runtime, bool active);
unsigned long __stdcall initialize(void* module);
} // namespace bhop
