#include "runtime.hpp"
#include <build_profile.hpp>
#include <exception>
#include <game/access.hpp>
#include <game/identity.hpp>
#include <windows.h>
namespace bhop {
namespace {
Runtime runtime;
}
void process_cpp(bool active) {
    try {
        process_command(runtime, active);
    } catch (const std::exception& e) {
        runtime.stopped = true;
        note(e.what());
        note("Bhop stopped after invalid state; restart the game before retrying.");
    } catch (...) {
        runtime.stopped = true;
        note("Bhop stopped after unknown exception.");
    }
}
void __fastcall on_move(std::uintptr_t self, int slot, bool active) {
    runtime.callback.call<void>(self, slot, active);
    if (runtime.stopped) {
        return;
    }
    __try {
        process_cpp(active);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        runtime.stopped = true;
        note("Bhop stopped after a runtime fault; restart the game.");
    }
}
DWORD start_impl() {
    note("Starting Inject-Bhop-Internal revision 4.");
    for (unsigned i = 0; i < 300; ++i) {
        if (GetModuleHandleW(L"client.dll") && GetModuleHandleW(L"schemasystem.dll") &&
            GetModuleHandleW(L"tier0.dll")) {
            break;
        }
        Sleep(100);
    }
    runtime.game.client = reinterpret_cast<std::uintptr_t>(GetModuleHandleW(L"client.dll"));
    if (!runtime.game.client || !verify_identity(runtime.game.client)) {
        note("Bhop unavailable: client identity or function bytes differ from the source build.");
        return 0;
    }
    runtime.game.schema = factory(L"schemasystem.dll", "SchemaSystem_001");
    const auto cvar = factory(L"tier0.dll", "VEngineCvar007");
    if (!runtime.game.schema || !cvar) {
        note("Bhop unavailable: required interface missing.");
        return 0;
    }
    runtime.game.fields = {
        static_cast<int>(find_field(runtime.game, "CCSPlayerController", "m_hPlayerPawn")),
        static_cast<int>(find_field(runtime.game, "C_BaseEntity", "m_iHealth")),
        static_cast<int>(find_field(runtime.game, "C_BaseEntity", "m_lifeState")),
        static_cast<int>(find_field(runtime.game, "C_BaseEntity", "m_fFlags")),
        static_cast<int>(find_field(runtime.game, "C_BaseEntity", "m_nActualMoveType"))};
    if (!runtime.game.fields.handle || !runtime.game.fields.health || !runtime.game.fields.life ||
        !runtime.game.fields.flags || !runtime.game.fields.move) {
        note("Bhop unavailable: required schema field missing.");
        return 0;
    }
    runtime.game.gravity_cvar = find_cvar(cvar, "sv_gravity");
    runtime.game.floor_cvar = find_cvar(cvar, "sv_standable_normal");
    runtime.game.auto_cvar = find_cvar(cvar, "sv_autobunnyhopping");
    if (!runtime.game.gravity_cvar || !runtime.game.floor_cvar || !runtime.game.auto_cvar) {
        note("Bhop unavailable: required cvar missing.");
        return 0;
    }
    if (!runtime.callback.create(
            reinterpret_cast<void*>(runtime.game.client + build_profile::create_move),
            reinterpret_cast<void*>(&on_move))) {
        runtime.callback.reset();
        note("Bhop unavailable: input hook creation failed.");
        return 0;
    }
    // Registered DLLs can be pinned. A manually mapped image has no loader handle;
    // its mapper must retain the entire image until process exit. Never self-unmap.
    HMODULE pinned{};
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                            reinterpret_cast<LPCWSTR>(&on_move), &pinned)) {
        note("No loader registration: mapper must keep the image allocated until game exit.");
    }
    if (!runtime.callback.enable()) {
        runtime.callback.reset();
        note("Bhop unavailable: input hook enable failed.");
        return 0;
    }
    note("Bhop ready automatically. Hold Space while moving. No menu or other features.");
    return 0;
}
DWORD start_cpp() {
    try {
        return start_impl();
    } catch (...) {
        note("Bhop initialization failed.");
        return 0;
    }
}
unsigned long __stdcall initialize(void*) {
    __try {
        return start_cpp();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        note("Bhop initialization fault.");
        return 0;
    }
}
} // namespace bhop
