#include <cstdio>
#include <fstream>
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

std::string run(Store& store, Expiry& expiry, const std::string& line,
                long long now = 1000) {
    bool changed = false;
    bool quit = false;
    return execute(store, expiry, line, changed, quit, now);
}

int main() {
    Store s;
    Expiry e;

    check("SET returns OK", run(s, e, "SET name Karna"), "OK");
    check("GET returns the value", run(s, e, "GET name"), "Karna");
    check("GET on a missing key returns (nil)", run(s, e, "GET nothing"), "(nil)");
    check("commands work in small letters", run(s, e, "get name"), "Karna");

    run(s, e, "SET city New Delhi");
    check("a value can have spaces", run(s, e, "GET city"), "New Delhi");

    check("SET without a value is an error",
          run(s, e, "SET lonely").substr(0, 5), "ERROR");
    check("unknown command is an error", run(s, e, "HELLO").substr(0, 5), "ERROR");
    check("empty line prints nothing", run(s, e, ""), "");

    check("DELETE an existing key returns 1", run(s, e, "DELETE name"), "1");
    check("GET after DELETE returns (nil)", run(s, e, "GET name"), "(nil)");
    check("DELETE a missing key returns 0", run(s, e, "DELETE name"), "0");

    bool changed = false;
    bool quit = false;
    execute(s, e, "SET a 1", changed, quit, 1000);
    check("SET marks the data as changed", changed ? "yes" : "no", "yes");
    execute(s, e, "GET a", changed, quit, 1000);
    check("GET does not change the data", changed ? "yes" : "no", "no");
    execute(s, e, "EXIT", changed, quit, 1000);
    check("EXIT asks the program to quit", quit ? "yes" : "no", "yes");

    // ---- saving and loading, including expiry times ----
    const std::string path = "test_data.txt";
    Store original;
    Expiry original_expiry;
    original["name"] = "Karna";
    original["city"] = "New Delhi";
    original["token"] = "abc def";
    original_expiry["token"] = 5000;
    check("save succeeds",
          save(original, original_expiry, path) ? "yes" : "no", "yes");

    Store loaded;
    Expiry loaded_expiry;
    load(loaded, loaded_expiry, path);
    check("load restores every key", std::to_string(loaded.size()), "3");
    check("load restores a simple value", loaded["name"], "Karna");
    check("load keeps spaces in a value", loaded["city"], "New Delhi");
    check("load restores an expiry time",
          std::to_string(loaded_expiry["token"]), "5000");
    check("a key saved without expiry has none",
          std::to_string(loaded_expiry.count("name")), "0");
    std::remove(path.c_str());

    // ---- the old file format must still load ----
    {
        std::ofstream old_file(path);
        old_file << "name Karna\n" << "age 25 years\n";
    }
    Store legacy;
    Expiry legacy_expiry;
    load(legacy, legacy_expiry, path);
    check("an old-format file still loads", legacy["name"], "Karna");
    check("old format keeps a value that starts with a number",
          legacy["age"], "25 years");
    std::remove(path.c_str());

    // ---- key expiry: the clock is passed in, so we can "travel in time" ----
    Store t;
    Expiry te;
    run(t, te, "SET token abc", 1000);
    check("TTL of a key with no expiry is -1", run(t, te, "TTL token", 1000), "-1");
    check("EXPIRE on an existing key returns 1",
          run(t, te, "EXPIRE token 10", 1000), "1");
    check("TTL counts down", run(t, te, "TTL token", 1004), "6");
    check("key is still readable before its time",
          run(t, te, "GET token", 1009), "abc");
    check("key is gone when its time is up", run(t, te, "GET token", 1010), "(nil)");
    check("TTL of an expired key is -2", run(t, te, "TTL token", 1010), "-2");
    check("EXPIRE on a missing key returns 0",
          run(t, te, "EXPIRE nothing 10", 1000), "0");

    run(t, te, "SET k v", 1000);
    check("EXPIRE with bad seconds is an error",
          run(t, te, "EXPIRE k abc", 1000).substr(0, 5), "ERROR");

    run(t, te, "SET session x", 2000);
    run(t, te, "EXPIRE session 10", 2000);
    run(t, te, "SET session y", 2005);
    check("a new SET removes the old expiry", run(t, te, "TTL session", 2005), "-1");

    execute(t, te, "SET temp 1", changed, quit, 3000);
    execute(t, te, "EXPIRE temp 5", changed, quit, 3000);
    check("EXPIRE changes the saved data", changed ? "yes" : "no", "yes");
    execute(t, te, "GET temp", changed, quit, 3005);
    check("removing an expired key marks the data as changed",
          changed ? "yes" : "no", "yes");

    // ---- a key that expired while the program was closed ----
    Store lt;
    Expiry lte;
    lt["old"] = "x";
    lte["old"] = 100;
    check("a key whose time passed is removed at the next command",
          run(lt, lte, "GET old", 200), "(nil)");

    if (failures == 0) {
        std::cout << "\nAll tests passed.\n";
        return 0;
    }
    std::cout << "\n" << failures << " test(s) failed.\n";
    return 1;
}