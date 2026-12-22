#include "access.hpp"
#include <build_profile.hpp>
#include <windows.h>
namespace bhop {
std::uintptr_t factory(const wchar_t* dll, const char* name) {
    const auto fn = GetProcAddress(GetModuleHandleW(dll), "CreateInterface");
    return fn ? reinterpret_cast<std::uintptr_t (*)(const char*, int*)>(fn)(name, nullptr) : 0;
}
std::uint32_t find_field(const GameContext& game, const char* cls, const char* name) {
    using namespace build_profile;
    const auto table = memory::read<std::uintptr_t>(game.schema);
    const auto scope =
        memory::call<std::uintptr_t>(memory::read<std::uintptr_t>(table + schema_scope_slot * 8),
                                     game.schema, "client.dll", nullptr);
    if (!scope) {
        return 0;
    }
    std::uintptr_t info{};
    memory::call<void>(
        memory::read<std::uintptr_t>(memory::read<std::uintptr_t>(scope) + schema_class_slot * 8),
        scope, &info, cls);
    if (!info) {
        return 0;
    }
    const auto count = memory::read<std::uint16_t>(info + schema_count);
    const auto fields = memory::read<std::uintptr_t>(info + schema_fields);
    if (!fields || count > 4096) {
        return 0;
    }
    for (unsigned i = 0; i < count; ++i) {
        const auto entry = fields + i * schema_stride;
        char text[128]{};
        const auto ptr = memory::read<std::uintptr_t>(entry);
        for (unsigned k = 0; k < 127; ++k) {
            text[k] = memory::read<char>(ptr + k);
            if (!text[k]) {
                break;
            }
        }
        if (std::string_view(text) == name) {
            const auto off = memory::read<std::uint32_t>(entry + schema_offset);
            return off > 0 && off <= 0x10000 ? off : 0;
        }
    }
    return 0;
}
bool name_is(const char* at, std::string_view expected) {
    for (std::size_t i = 0; i <= expected.size(); ++i) {
        char c{};
        if (!memory::try_copy(reinterpret_cast<std::uintptr_t>(at + i), &c, 1) ||
            c != (i == expected.size() ? 0 : expected[i])) {
            return false;
        }
    }
    return true;
}
c_convar* find_cvar(std::uintptr_t system, std::string_view name) {
    using E = interfaces::c_engine_cvar;
    const auto list = memory::read<std::uintptr_t>(system + offsetof(E, m_container));
    auto index = memory::read<std::uint16_t>(system + offsetof(E, m_head));
    for (unsigned n = 0; list && index != 0xffff && n < 0xffff; ++n) {
        const auto e =
            memory::read<E::cvar_container_t>(list + index * sizeof(E::cvar_container_t));
        const char* text{};
        if (e.m_cvar && memory::try_copy(reinterpret_cast<std::uintptr_t>(e.m_cvar), &text, 8) &&
            name_is(text, name)) {
            return e.m_cvar;
        }
        index = static_cast<std::uint16_t>(e.m_next_index);
    }
    return nullptr;
}

} // namespace bhop
