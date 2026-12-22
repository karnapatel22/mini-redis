#include <iostream>
#include <string>

#include "redis.hpp"

const std::string DATA_FILE = "data.txt";

int main() {
    Store store;
    load(store, DATA_FILE);

    std::string line;
    std::cout << "Mini Redis. Commands: SET, GET, DELETE, EXIT\n";

    while (true) {
        std::cout << "> ";
        if (!std::getline(std::cin, line)) break;

        bool changed = false;
        bool quit = false;
        std::string reply = execute(store, line, changed, quit);
        if (quit) break;

        if (changed && !save(store, DATA_FILE)) {
            std::cout << "ERROR: could not save data\n";
            continue;
        }
        if (!reply.empty()) std::cout << reply << "\n";
    }
    return 0;
}