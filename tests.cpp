#include <cstdio>
#include <iostream>
#include <string>

#include "redis.hpp"

int failures = 0;

void check(const std::string& name, const std::string& actual,
           const std::string& expected) {
    if (actual == expected) {
        std::cout << "PASS: " << name << "\n";
    } else {
        std::cout << "FAIL: " << name << " (expected \"" << expected
                  << "\", got \"" << actual << "\")\n";
        failures++;
    }
}

std::string run(Store& store, const std::string& line) {
    bool changed = false;
    bool quit = false;
    return execute(store, line, changed, quit);
}

int main() {
    Store s;

    check("SET returns OK", run(s, "SET name Karna"), "OK");
    check("GET returns the value", run(s, "GET name"), "Karna");
    check("GET on a missing key returns (nil)", run(s, "GET nothing"), "(nil)");
    check("commands work in small letters", run(s, "get name"), "Karna");

    run(s, "SET city New Delhi");
    check("a value can have spaces", run(s, "GET city"), "New Delhi");

    check("SET without a value is an error",
          run(s, "SET lonely").substr(0, 5), "ERROR");
    check("unknown command is an error", run(s, "HELLO").substr(0, 5), "ERROR");
    check("empty line prints nothing", run(s, ""), "");

    check("DELETE an existing key returns 1", run(s, "DELETE name"), "1");
    check("GET after DELETE returns (nil)", run(s, "GET name"), "(nil)");
    check("DELETE a missing key returns 0", run(s, "DELETE name"), "0");

    bool changed = false;
    bool quit = false;
    execute(s, "SET a 1", changed, quit);
    check("SET marks the data as changed", changed ? "yes" : "no", "yes");
    execute(s, "GET a", changed, quit);
    check("GET does not change the data", changed ? "yes" : "no", "no");
    execute(s, "EXIT", changed, quit);
    check("EXIT asks the program to quit", quit ? "yes" : "no", "yes");

    const std::string path = "test_data.txt";
    Store original;
    original["name"] = "Karna";
    original["city"] = "New Delhi";
    check("save succeeds", save(original, path) ? "yes" : "no", "yes");

    Store loaded;
    load(loaded, path);
    check("load restores every key", std::to_string(loaded.size()), "2");
    check("load restores a simple value", loaded["name"], "Karna");
    check("load keeps spaces in a value", loaded["city"], "New Delhi");
    std::remove(path.c_str());

    if (failures == 0) {
        std::cout << "\nAll tests passed.\n";
        return 0;
    }
    std::cout << "\n" << failures << " test(s) failed.\n";
    return 1;
}