#pragma once
#include <string>
#include <string_view>
namespace bhop {
void note(const char* message);
class StatusLog {
public:
    void publish(std::string_view message);

private:
    std::string previous_;
};
} // namespace bhop
