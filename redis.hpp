#pragma once

#include <cctype>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <unordered_map>

using Store = std::unordered_map<std::string, std::string>;
// key -> the moment (in seconds since 1970) when that key expires
using Expiry = std::unordered_map<std::string, long long>;

// First line of the data file. Its absence means the old file format.
inline const std::string FILE_HEADER = "MINIREDIS 2";

inline long long now_seconds() {
    using namespace std::chrono;
    return duration_cast<seconds>(system_clock::now().time_since_epoch()).count();
}

// File format, one line per key:   key expiry value
// expiry is a number, or "-" when the key never expires.
inline bool save(const Store& store, const Expiry& expiry, const std::string& path) {
    const std::string temp = path + ".tmp";
    {
        std::ofstream out(temp);
        out << FILE_HEADER << "\n";
        for (const auto& pair : store) {
            out << pair.first << " ";
            auto it = expiry.find(pair.first);
            if (it == expiry.end()) out << "-";
            else out << it->second;
            out << " " << pair.second << "\n";
        }
        out.flush();
        if (!out) return false;
    }
    std::error_code ec;
    std::filesystem::rename(temp, path, ec);
    return !ec;
}

inline void load(Store& store, Expiry& expiry, const std::string& path) {
    std::ifstream in(path);
    std::string line;
    bool have_line = static_cast<bool>(std::getline(in, line));

    bool new_format = false;
    if (have_line && line == FILE_HEADER) {
        new_format = true;
        have_line = static_cast<bool>(std::getline(in, line));
    }

    while (have_line) {
        std::istringstream parts(line);
        std::string key, value;
        parts >> key;
        if (!key.empty()) {
            if (new_format) {
                std::string when;
                parts >> when;
                std::getline(parts >> std::ws, value);
                store[key] = value;
                if (when != "-") {
                    try {
                        expiry[key] = std::stoll(when);
                    } catch (...) {
                        // a damaged expiry number: keep the key, ignore the expiry
                    }
                }
            } else {
                std::getline(parts >> std::ws, value);
                store[key] = value;
            }
        }
        have_line = static_cast<bool>(std::getline(in, line));
    }
}

// Removes every key whose time is up. Returns true if anything was removed.
inline bool purge_expired(Store& store, Expiry& expiry, long long now) {
    bool removed_any = false;
    for (auto it = expiry.begin(); it != expiry.end();) {
        if (it->second <= now) {
            store.erase(it->first);
            it = expiry.erase(it);
            removed_any = true;
        } else {
            ++it;
        }
    }
    return removed_any;
}

// Runs one command line and returns the reply text.
// changed = true if the saved data was modified (so the caller should save).
// quit = true if the user typed EXIT.
// now = the current time in seconds (passed in so tests can control it).
inline std::string execute(Store& store, Expiry& expiry, const std::string& line,
                           bool& changed, bool& quit, long long now) {
    changed = purge_expired(store, expiry, now);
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
        expiry.erase(key);  // a fresh SET clears any old expiry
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
        expiry.erase(key);
        if (removed > 0) changed = true;
        return std::to_string(removed);
    }
    if (cmd == "EXPIRE" && !key.empty() && !value.empty()) {
        long long seconds = 0;
        size_t used = 0;
        try {
            seconds = std::stoll(value, &used);
        } catch (...) {
            return "ERROR: seconds must be a whole number above 0";
        }
        if (used != value.size() || seconds <= 0) {
            return "ERROR: seconds must be a whole number above 0";
        }
        if (store.find(key) == store.end()) return "0";
        expiry[key] = now + seconds;
        changed = true;  // the expiry time is saved in the data file now
        return "1";
    }
    if (cmd == "TTL" && !key.empty()) {
        if (store.find(key) == store.end()) return "-2";
        auto it = expiry.find(key);
        if (it == expiry.end()) return "-1";
        return std::to_string(it->second - now);
    }
    if (!cmd.empty()) {
        return "ERROR: use SET, GET, DELETE, EXPIRE, TTL or EXIT";
    }
    return "";
}