#pragma once
#include "context.hpp"
#include <platform/memory.hpp>
#include <string_view>
namespace bhop {
std::uintptr_t factory(const wchar_t* dll, const char* name);
std::uint32_t find_field(const GameContext& game, const char* class_name, const char* field_name);
bool name_is(const char* address, std::string_view expected);
c_convar* find_cvar(std::uintptr_t system, std::string_view name);
template <class T> bool read_cvar(c_convar* variable, std::string_view name, T& value) {
    const char* text{};
    const auto address = reinterpret_cast<std::uintptr_t>(variable);
    return variable &&
           memory::try_copy(address + offsetof(c_convar, m_name), &text, sizeof(text)) &&
           name_is(text, name) &&
           memory::try_copy(address + offsetof(c_convar, m_value), &value, sizeof(value));
}
} // namespace bhop
