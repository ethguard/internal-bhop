#include "jump_edit.hpp"
#include "runtime.hpp"
#include <build_profile.hpp>
#include <cstdint>
#include <game/access.hpp>
#include <game/prediction.hpp>
#include <game/serialization.hpp>
#include <platform/memory.hpp>
#include <stdexcept>
#include <utilities/proto/command_state.hpp>
#include <utilities/proto/movement_steps.hpp>
#include <windows.h>
namespace bhop {
proto::subtick_move_step* acquire(std::uintptr_t client,
                                  proto::repeated_ptr_field<proto::subtick_move_step>* moves) {
    if (moves->m_current_size >= 128) {
        return nullptr;
    }
    if (moves->m_rep && moves->m_current_size < moves->m_rep->allocated_size) {
        auto* raw = moves->m_rep->elements[moves->m_current_size];
        if (raw) {
            ++moves->m_current_size;
            auto* step = proto::impl_ptr<proto::subtick_move_step>(raw);
            *step = {};
            return step;
        }
    }
    auto* raw = memory::call<void*>(client + build_profile::subtick_move_alloc, moves->m_arena);
    if (!raw) {
        return nullptr;
    }
    memory::call<std::uintptr_t>(client + build_profile::utl_vector_push,
                                 reinterpret_cast<std::uintptr_t>(moves),
                                 reinterpret_cast<std::uintptr_t>(raw));
    auto* step = proto::impl_ptr<proto::subtick_move_step>(raw);
    *step = {};
    return step;
}
void process_command(Runtime& runtime, bool active) {
    DWORD foreground{};
    GetWindowThreadProcessId(GetForegroundWindow(), &foreground);
    if (!active || foreground != GetCurrentProcessId() || !(GetAsyncKeyState(VK_SPACE) & 0x8000)) {
        runtime.commands.reset();
        runtime.status.publish("Waiting: active gameplay, game focus and Space required.");
        return;
    }
    using namespace build_profile;
    const auto controller =
        memory::read<std::uintptr_t>(runtime.game.client + local_player_controller);
    if (!controller) {
        runtime.commands.reset();
        runtime.status.publish("Waiting: local controller unavailable.");
        return;
    }
    const auto handle = memory::read<std::uint32_t>(controller + runtime.game.fields.handle);
    if (!handle || handle == 0xffffffffu) {
        runtime.commands.reset();
        runtime.status.publish("Waiting: player pawn handle unavailable.");
        return;
    }
    const auto list = memory::read<std::uintptr_t>(runtime.game.client + entity_list);
    if (!list) {
        runtime.commands.reset();
        runtime.status.publish("Waiting: entity list unavailable.");
        return;
    }
    const auto page =
        memory::read<std::uintptr_t>(list + entity_pages + ((handle & 0x7fff) >> 9) * 8);
    if (!page) {
        runtime.commands.reset();
        runtime.status.publish("Waiting: entity page unavailable.");
        return;
    }
    const auto slot = page + (handle & 0x1ff) * entity_stride;
    if (memory::read<std::uint32_t>(slot + entity_serial) != handle) {
        runtime.commands.reset();
        runtime.status.publish("Waiting: entity handle serial mismatch.");
        return;
    }
    const auto pawn = memory::read<std::uintptr_t>(slot);
    if (!pawn) {
        runtime.commands.reset();
        runtime.status.publish("Waiting: player pawn unavailable.");
        return;
    }
    const auto health = memory::read<int>(pawn + runtime.game.fields.health);
    const auto life = memory::read<std::uint8_t>(pawn + runtime.game.fields.life);
    const auto mode = memory::read<std::uint8_t>(pawn + runtime.game.fields.move);
    if (health <= 0 || health > 5000 || life || mode == ladder || mode == noclip) {
        runtime.commands.reset();
        runtime.status.publish("Waiting: living player in normal movement required.");
        return;
    }
    const auto storage =
        memory::call<std::uintptr_t>(runtime.game.client + get_usercmd_base, controller);
    if (!storage) {
        runtime.status.publish("Waiting: command storage unavailable.");
        return;
    }
    const auto sequence = memory::read<int>(storage + command_sequence);
    if (sequence <= 0) {
        runtime.status.publish("Waiting: command sequence unavailable.");
        return;
    }
    auto* cmd = memory::call<runtime_abi::usercmd*>(runtime.game.client + get_usercmd, controller,
                                                    sequence);
    if (!cmd || !proto::movement_command_ready(cmd->csgo_user_cmd)) {
        runtime.commands.reset();
        runtime.status.publish("Waiting: complete command messages unavailable.");
        return;
    }
    if (!(cmd->buttons.value & 2)) {
        runtime.commands.reset();
        runtime.status.publish("Waiting: game command has no jump input.");
        return;
    }
    std::uint8_t automatic{};
    if (!read_cvar(runtime.game.auto_cvar, "sv_autobunnyhopping", automatic) || automatic > 1) {
        throw std::runtime_error("invalid automatic jump cvar");
    }
    if (automatic) {
        runtime.commands.reset();
        runtime.status.publish("Server automatic bunnyhop already enabled.");
        return;
    }
    const bool ground = (memory::read<std::uint32_t>(pawn + runtime.game.fields.flags) & 1) != 0;
    const auto plan =
        runtime.commands.for_plan(pawn, static_cast<std::uint32_t>(cmd->command_number), ground,
                                  [&]() { return predict_landing(runtime.game, pawn); });
    auto* base = cmd->csgo_user_cmd.mutable_base();
    if (!apply_jump(plan, cmd->buttons, *base,
                    [&](auto* moves) { return acquire(runtime.game.client, moves); })) {
        runtime.commands.reset();
        runtime.status.publish("Waiting: jump event allocation failed.");
        return;
    }
    if (!serialize_command(runtime.game.client, base)) {
        throw std::runtime_error("Command serialization failed");
    }
    runtime.status.publish(ground           ? "Bhop applied: grounded command."
                           : plan.predicted ? "Bhop applied: predicted landing command."
                                            : "Bhop applied: airborne release command.");
}

} // namespace bhop
