#include "test_support.hpp"
#include <bhop/jump_state.hpp>
struct V {
    float x{}, y{}, z{};
    V operator+(V b) const {
        return {x + b.x, y + b.y, z + b.z};
    }
    V operator-(V b) const {
        return {x - b.x, y - b.y, z - b.z};
    }
    V operator*(float s) const {
        return {x * s, y * s, z * s};
    }
};
struct Hit {
    bool all_solid{};
    float fraction{1};
    V normal{0, 0, 1};
};
void landing_tests() {
    using namespace bhop;
    JumpState state;
    int predictions{};
    auto predict = [&]() -> std::optional<float> {
        ++predictions;
        return .5f;
    };
    auto p = state.for_plan(1, 1, true, predict);
    CHECK(p.press && !p.predicted && predictions == 0);
    p = state.for_plan(1, 2, false, predict);
    CHECK(p.press && p.predicted && p.when == .5f && predictions == 1);
    p = state.for_plan(1, 2, false, predict);
    CHECK(predictions == 1 && p.predicted);
    p = state.for_plan(2, 2, false, predict);
    CHECK(predictions == 2);
    state.reset();
    p = state.for_plan(2, 2, false, []() -> std::optional<float> { return {}; });
    CHECK(!p.press);
    auto clear = [](V, V) { return Hit{}; };
    CHECK(!landing_fraction(V{0, 0, 10}, V{0, 0, 100}, 800, .7f, clear));
    CHECK(!landing_fraction(V{0, 0, 10}, V{0, 0, -100}, 800, .7f, clear));
    auto contact = [](V, V) { return Hit{false, .5f, {0, 0, 1}}; };
    const auto landing = landing_fraction(V{0, 0, 10}, V{0, 0, -100}, 800, .7f, contact);
    CHECK(landing && *landing > 0 && *landing < 1);
    auto wall = [](V, V) { return Hit{false, .5f, {1, 0, 0}}; };
    CHECK(!landing_fraction(V{0, 0, 10}, V{0, 0, -100}, 800, .7f, wall));
    auto solid = [](V, V) { return Hit{true, 0, {0, 0, 1}}; };
    CHECK(!landing_fraction(V{0, 0, 10}, V{0, 0, -100}, 800, .7f, solid));
}
