#pragma once

#include <cctype>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <unordered_map>

using Store = std::unordered_map<std::string, std::string>;

inline bool save(const Store& store, const std::string& path) {
    const std::string temp = path + ".tmp";
    {
        std::ofstream out(temp);
        for (const auto& pair : store) {
            out << pair.first << " " << pair.second << "\n";
        }
        out.flush();
        if (!out) return false;
    }
    std::error_code ec;
    std::filesystem::rename(temp, path, ec);
    return !ec;
}

inline void load(Store& store, const std::string& path) {
    std::ifstream in(path);
    std::string line;
    while (std::getline(in, line)) {
        std::istringstream parts(line);
        std::string key, value;
        parts >> key;
        std::getline(parts >> std::ws, value);
        if (!key.empty()) store[key] = value;
    }
}

// Runs one command line and returns the reply text.
// changed = true if the data was modified (so the caller should save).
// quit = true if the user typed EXIT.
inline std::string execute(Store& store, const std::string& line,
                           bool& changed, bool& quit) {
    changed = false;
    quit = false;

    std::istringstream input(line);
    std::string cmd, key, value;
    input >> cmd >> key;
    std::getline(input >> std::ws, value);

    for (char& c : cmd) {
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }

    if (cmd == "EXIT") {
        quit = true;
        return "";
    }
    if (cmd == "SET" && !key.empty() && !value.empty()) {
        store[key] = value;
        changed = true;
        return "OK";
    }
    if (cmd == "GET" && !key.empty()) {
        auto it = store.find(key);
        if (it == store.end()) return "(nil)";
        return it->second;
    }
    if (cmd == "DELETE" && !key.empty()) {
        size_t removed = store.erase(key);
        changed = removed > 0;
        return std::to_string(removed);
    }
    if (!cmd.empty()) {
        return "ERROR: use SET key value, GET key, DELETE key or EXIT";
    }
    return "";
}