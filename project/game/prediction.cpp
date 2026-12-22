#include "prediction.hpp"
#include "access.hpp"
#include <algorithm>
#include <bhop/landing.hpp>
#include <build_profile.hpp>
#include <cmath>
#include <cstdint>
namespace bhop {
struct TraceSnapshot {
    std::uintptr_t client{}, manager{};
    runtime_abi::ray shape{};
    alignas(8) runtime_abi::player_movement_filter filter{};
    math::vector3 origin{}, velocity{};
    float gravity{}, floor{};
    bool load(const GameContext& game, std::uintptr_t pawn) {
        client = game.client;
        std::uintptr_t node{};
        if (!memory::try_copy(game.client + build_profile::game_trace_manager_storage, &manager,
                              sizeof(manager)) ||
            !manager) {
            return false;
        }
        shape.type = 2;
        const int collision = find_field(game, "C_BaseModelEntity", "m_Collision");
        if (collision <= 0 || collision > 0x10000) {
            return false;
        }
        if (!memory::read_field(pawn + collision,
                                find_field(game, "CCollisionProperty", "m_vecMins"), shape.mins) ||
            !memory::read_field(pawn + collision,
                                find_field(game, "CCollisionProperty", "m_vecMaxs"), shape.maxs)) {
            return false;
        }
        const auto finite = [](const math::vector3& v) {
            return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
        };
        if (!finite(shape.mins) || !finite(shape.maxs) || shape.maxs.x <= shape.mins.x ||
            shape.maxs.y <= shape.mins.y || shape.maxs.z <= shape.mins.z ||
            shape.maxs.x - shape.mins.x > 128 || shape.maxs.y - shape.mins.y > 128 ||
            shape.maxs.z - shape.mins.z > 128) {
            return false;
        }
        const int attribute = find_field(game, "CCollisionProperty", "m_collisionAttribute");
        std::uint64_t mask{};
        std::uint32_t flags{};
        if (attribute <= 0 || attribute > 0x10000 ||
            !memory::read_field(
                pawn + collision + attribute,
                find_field(game, "VPhysicsCollisionAttribute_t", "m_nInteractsWith"), mask) ||
            !mask ||
            !memory::read_field(pawn, find_field(game, "C_BaseEntity", "m_fFlags"), flags)) {
            return false;
        }
        if (flags & 0x10) {
            mask |= 0x20;
        }
        float scale{};
        if (!memory::read_field(pawn, find_field(game, "C_BaseEntity", "m_pGameSceneNode"), node) ||
            !memory::read_field(node, find_field(game, "CGameSceneNode", "m_vecAbsOrigin"),
                                origin) ||
            !memory::read_field(pawn, find_field(game, "C_BaseEntity", "m_vecAbsVelocity"),
                                velocity) ||
            !memory::read_field(pawn, find_field(game, "C_BaseEntity", "m_flGravityScale"),
                                scale)) {
            return false;
        }
        float server_gravity{};
        if (!read_cvar(game.gravity_cvar, "sv_gravity", server_gravity) ||
            !read_cvar(game.floor_cvar, "sv_standable_normal", floor)) {
            return false;
        }
        gravity = server_gravity * scale;
        if (!finite(origin) || !finite(velocity) || !std::isfinite(gravity) || gravity < 0 ||
            gravity > 10000 || !std::isfinite(floor) || floor < .5f || floor > 1) {
            return false;
        }

        memory::call<void>(game.client + build_profile::trace_filter_set_collision, &filter, pawn,
                           mask, 11);
        return true;
    }
    runtime_abi::result trace(const math::vector3& from, const math::vector3& to) {
        runtime_abi::result result{};
        result.fraction = NAN;
        auto bounds = shape;
        memory::call<bool>(client + build_profile::trace_ray, manager, &bounds, &from, &to, &filter,
                           &result);
        return result;
    }
};
std::optional<float> predict_landing(const GameContext& game, std::uintptr_t pawn) {
    TraceSnapshot snapshot;
    if (!snapshot.load(game, pawn)) {
        return {};
    }
    return landing_fraction(
        snapshot.origin, snapshot.velocity, snapshot.gravity, snapshot.floor,
        [&](const auto& from, const auto& to) { return snapshot.trace(from, to); });
}

} // namespace bhop
