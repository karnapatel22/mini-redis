#include <cctype>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_map>

const std::string DATA_FILE = "data.txt";
const std::string TEMP_FILE = "data.txt.tmp";

bool save(const std::unordered_map<std::string, std::string>& store) {
    {
        std::ofstream out(TEMP_FILE);
        for (const auto& pair : store) {
            out << pair.first << " " << pair.second << "\n";
        }
        out.flush();
        if (!out) return false;
    }
    std::error_code ec;
    std::filesystem::rename(TEMP_FILE, DATA_FILE, ec);
    return !ec;
}

void load(std::unordered_map<std::string, std::string>& store) {
    std::ifstream in(DATA_FILE);
    std::string line;
    while (std::getline(in, line)) {
        std::istringstream parts(line);
        std::string key, value;
        parts >> key;
        std::getline(parts >> std::ws, value);
        if (!key.empty()) store[key] = value;
    }
}

int main() {
    std::unordered_map<std::string, std::string> store;
    load(store);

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
            if (save(store)) std::cout << "OK\n";
            else std::cout << "ERROR: could not save data\n";
        } else if (cmd == "GET" && !key.empty()) {
            auto it = store.find(key);
            if (it == store.end()) std::cout << "(nil)\n";
            else std::cout << it->second << "\n";
        } else if (cmd == "DELETE" && !key.empty()) {
            size_t removed = store.erase(key);
            if (save(store)) std::cout << removed << "\n";
            else std::cout << "ERROR: could not save data\n";
        } else if (!cmd.empty()) {
            std::cout << "ERROR: use SET key value, GET key, DELETE key or EXIT\n";
        }
    }
    return 0;
}