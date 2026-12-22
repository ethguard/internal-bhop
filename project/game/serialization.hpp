#pragma once
#include <cstdint>
#include <utilities/proto/proto.hpp>
namespace bhop {
bool serialize_command(std::uintptr_t client, proto::base_usercmd_pb* base);
}
