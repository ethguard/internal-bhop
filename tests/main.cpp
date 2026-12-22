#include <exception>
#include <iostream>

void landing_tests();
void command_tests();

int main() {
    try {
        landing_tests();
        command_tests();
        std::cout << "PASS: landing prediction, command caching, jump editing, allocation failure, "
                     "and CRC source bounds\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
