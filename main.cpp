#include <iostream>
#include <string>

#include "redis.hpp"

const std::string DATA_FILE = "data.txt";

int main() {
    Store store;
    Expiry expiry;
    load(store, expiry, DATA_FILE);

    std::string line;
    std::cout << "Mini Redis. Commands: SET, GET, DELETE, EXPIRE, TTL, EXIT\n";

    while (true) {
        std::cout << "> ";
        if (!std::getline(std::cin, line)) break;

        bool changed = false;
        bool quit = false;
        std::string reply = execute(store, expiry, line, changed, quit, now_seconds());

        if (changed && !save(store, expiry, DATA_FILE)) {
            std::cout << "ERROR: could not save data\n";
        } else if (!reply.empty()) {
            std::cout << reply << "\n";
        }
        if (quit) break;
    }
    return 0;
}