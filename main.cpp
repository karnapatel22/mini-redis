#include <cctype>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_map>

int main() {
    std::unordered_map<std::string, std::string> store;
    std::string line;
    std::cout << "Mini Redis. Commands: SET, GET, DELETE, EXIT\n";

    while (true) {
        std::cout << "> ";
        if (!std::getline(std::cin, line)) break;

        std::istringstream input(line);
        std::string cmd, key, value;
        input >> cmd >> key;
        std::getline(input >> std::ws, value);

        for (char& c : cmd) {
            c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        }

        if (cmd == "EXIT") {
            break;
        } else if (cmd == "SET" && !key.empty() && !value.empty()) {
            store[key] = value;
            std::cout << "OK\n";
        } else if (cmd == "GET" && !key.empty()) {
            auto it = store.find(key);
            if (it == store.end()) std::cout << "(nil)\n";
            else std::cout << it->second << "\n";
        } else if (cmd == "DELETE" && !key.empty()) {
            std::cout << store.erase(key) << "\n";
        } else if (!cmd.empty()) {
            std::cout << "ERROR: use SET key value, GET key, DELETE key or EXIT\n";
        }
    }
    return 0;
}