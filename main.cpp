#include <iostream>
#include <string>

int main() {
    std::string line;
    std::cout << "Mini Redis. Type EXIT to quit.\n";

    while (true) {
        std::cout << "> ";
        if (!std::getline(std::cin, line)) break;
        if (line == "EXIT") break;
        std::cout << "You typed: " << line << "\n";
    }
    return 0;
}