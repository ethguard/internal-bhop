#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>

namespace bhop {
// All fractions are within one command, not seconds. Trace adapters use the
// current player hull and map collision; no assumed floor height is involved.
template <class V, class Trace>
std::optional<float> landing_fraction(V position, V velocity, float gravity, float standable,
                                      Trace trace) {
    const auto finite = [](const V& v) {
        return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
    };
    if (!finite(position) || !finite(velocity) || !std::isfinite(gravity) || gravity < 0 ||
        gravity > 10000 || !std::isfinite(standable) || standable < 0.5f || standable > 1 ||
        velocity.z > 0) {
        return {};
    }
    constexpr float dt = 1.0f / 64.0f, slice = dt / 4;
    for (int segment = 0; segment < 4; ++segment) {
        velocity.z -= gravity * slice * 0.5f;
        float elapsed = 0;
        for (int contact = 0; contact < 3 && elapsed < 1; ++contact) {
            const V end = position + velocity * (slice * (1 - elapsed));
            const auto hit = trace(position, end);
            if (hit.all_solid || !std::isfinite(hit.fraction) || hit.fraction < 0 ||
                hit.fraction > 1) {
                return {};
            }
            if (hit.fraction == 1) {
                position = end;
                break;
            }
            if (!finite(hit.normal) || hit.normal.z < -1.001f || hit.normal.z > 1.001f) {
                return {};
            }
            const float time = (segment + elapsed + (1 - elapsed) * hit.fraction) * 0.25f;
            if (velocity.z <= 0 && hit.normal.z >= standable) {
                // Do not move a landing in the next command back into this one.
                const float press = time + 1.0f / 256.0f;
                if (press >= 1) {
                    return {};
                }
                return std::max(1.0f / 64.0f, press);
            }
            position = position + (end - position) * hit.fraction;
            elapsed += (1 - elapsed) * hit.fraction;
            const float into =
                velocity.x * hit.normal.x + velocity.y * hit.normal.y + velocity.z * hit.normal.z;
            if (into >= -0.0001f) {
                return {}; // No progress; avoid repeated flush-plane hits.
            }
            velocity = velocity - hit.normal * into;
            if (hit.fraction < 0.0001f) {
                position = position + hit.normal * 0.03125f;
            }
        }
        velocity.z -= gravity * slice * 0.5f;
    }
    return {};
}
struct JumpPlan {
    bool press{};
    bool predicted{};
    float when{1.0f / 64.0f};
};
} // namespace bhop
