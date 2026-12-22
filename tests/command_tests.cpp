#include "test_support.hpp"
#include <array>
#include <bhop/jump_edit.hpp>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <utilities/proto/crc_string_view.hpp>

namespace {
struct Buttons {
    std::uint64_t value{}, value_changed{}, value_scroll{};
};
template <class T> struct Message {
    std::byte prefix[proto::message_impl_offset]{};
    T value{};
};
static_assert(offsetof(Message<proto::subtick_move_step>, value) == proto::message_impl_offset);

struct CommandFixture {
    struct Rep {
        int allocated_size{16};
        void* elements[16]{};
    } rep;
    std::array<Message<proto::subtick_move_step>, 16> messages{};
    Message<proto::in_button_state_pb> button_message;
    proto::base_usercmd_pb base{};
    Buttons buttons;

    CommandFixture() {
        base.m_buttons_pb = reinterpret_cast<proto::in_button_state_pb*>(&button_message);
        base.m_subtick_moves.m_total_size = 16;
        base.m_subtick_moves.m_rep =
            reinterpret_cast<proto::repeated_ptr_field<proto::subtick_move_step>::rep_t*>(&rep);
    }
    proto::subtick_move_step* allocate() {
        const auto i = base.m_subtick_moves.m_current_size;
        if (i >= 16) {
            return nullptr;
        }
        rep.elements[i] = &messages[i];
        ++base.m_subtick_moves.m_current_size;
        messages[i].value = {};
        return &messages[i].value;
    }
};
} // namespace

void command_tests() {
    CommandFixture command;
    command.buttons = {6, 8, 6};
    auto* native = command.allocate();
    native->set_button(6);
    native->set_when(.3f);
    native->set_analog_forward_delta(.25f);
    auto allocate = [&](auto*) { return command.allocate(); };
    CHECK(bhop::apply_jump({true, true, .5f}, command.buttons, command.base, allocate));
    CHECK(command.buttons.value == 6);
    CHECK(command.buttons.value_changed == 10);
    CHECK(command.buttons.value_scroll == 4);
    CHECK(native->button() == 4);
    CHECK(native->analog_forward_delta() == .25f);
    CHECK(command.base.buttons_pb()->buttonstate1() == command.buttons.value);
    CHECK(command.base.subtick_moves_size() == 3);
    CHECK(command.base.mutable_subtick_moves(0)->when() == 0);
    CHECK(command.base.mutable_subtick_moves(2)->when() == .5f);

    CHECK(bhop::apply_jump({true, true, .5f}, command.buttons, command.base, allocate));
    CHECK(command.base.subtick_moves_size() == 3);
    CHECK(bhop::apply_jump({false, false, 0}, command.buttons, command.base, allocate));
    CHECK(command.buttons.value == 4);
    CHECK(native->button() == 4);

    CommandFixture failed;
    failed.buttons = {6, 8, 6};
    int allocations{};
    auto fail_second = [&](auto*) -> proto::subtick_move_step* {
        return ++allocations == 1 ? failed.allocate() : nullptr;
    };
    CHECK(!bhop::apply_jump({true, false, .2f}, failed.buttons, failed.base, fail_second));
    CHECK(failed.base.subtick_moves_size() == 0);
    CHECK(failed.buttons.value == 6 && failed.buttons.value_changed == 8 &&
          failed.buttons.value_scroll == 6);

    CHECK(!bhop::apply_jump({true, false, std::numeric_limits<float>::quiet_NaN()}, failed.buttons,
                            failed.base, fail_second));
    failed.base.m_subtick_moves.m_current_size = -1;
    CHECK(!bhop::apply_jump({false, false, 0}, failed.buttons, failed.base, fail_second));

    std::array<std::uint8_t, 64> storage{};
    CHECK(game_abi::borrow_crc_string(storage, 63).size == 63);
    CHECK(!game_abi::borrow_crc_string(storage, 64).data);
    CHECK(!game_abi::borrow_crc_string(std::span(storage).first(16), 0).data);
}
