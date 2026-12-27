# Mini Redis

A small key-value database written in C++17 from scratch, built to learn how databases like Redis work inside.

## Features

- `SET`, `GET` and `DELETE` for storing, reading and removing data
- Key expiry with `EXPIRE` and `TTL`
- Data is saved to a file, so it survives restarts (expiry times too)
- Crash-safe saving: a crash in the middle of a save cannot leave a half-written file
- 33 automated tests
- No external libraries

## Commands

| Command | What it does | Reply |
|---|---|---|
| `SET key value` | Stores the value under the key. The value can contain spaces. Clears any old expiry on that key. | `OK` |
| `GET key` | Reads the value back. | The value, or `(nil)` if the key does not exist |
| `DELETE key` | Removes the key. | `1` if removed, `0` if it was not there |
| `EXPIRE key seconds` | The key is removed automatically after that many seconds. | `1`, or `0` if the key does not exist |
| `TTL key` | Shows the seconds left before the key expires. | A number, `-1` if the key has no expiry, `-2` if the key does not exist |
| `EXIT` | Closes the program. | |

Commands work in capital or small letters. Keys cannot contain spaces.

## Example session

```
> SET name Karna
OK
> GET name
Karna
> EXPIRE name 30
1
> TTL name
29
> GET missing
(nil)
> DELETE name
1
> EXIT
```

## Build and run

You need a C++ compiler with C++17 support, such as g++ (MSYS2 GCC on Windows).

```
g++ -std=c++17 -Wall -Wextra main.cpp -o miniredis.exe
.\miniredis.exe
```

## Run the tests

```
g++ -std=c++17 -Wall -Wextra tests.cpp -o tests.exe
.\tests.exe
```

Each check prints `PASS` or `FAIL`, and the run ends with `All tests passed.` The tests save to a separate `test_data.txt`, so your real data is never touched.

## How it works

- **Storage:** a hash map (`std::unordered_map`) holds key to value in memory, so lookups, inserts and deletes take about the same time however much data there is. A second map holds key to expiry time.
- **Commands:** `execute()` in `redis.hpp` takes one line of text and returns the reply as text. It does no printing or reading, so the tests can call it directly.
- **Saving:** after every change the whole database is written to `data.txt`. The first line is a version header, `MINIREDIS 2`, then one line per key in the form `key expiry value`. The expiry is `-` when the key never expires. Files in the older format, without the header, still load.
- **Crash-safe saving:** the data is first written to `data.txt.tmp` and then renamed over `data.txt`. The rename is a single quick step, so `data.txt` is always either the complete old version or the complete new version.
- **Expiry:** expiry times are absolute (seconds since 1970), so they survive restarts. Expired keys are removed at the start of every command. The current time is passed into `execute()`, so the tests can simulate time passing instead of waiting.

## Project structure

| File | Purpose |
|---|---|
| `main.cpp` | The program you run: reads commands and prints replies |
| `redis.hpp` | The logic: storage, saving, loading, command handling, expiry |
| `tests.cpp` | Automated tests for the logic |

## Known limitations

- Keys cannot contain spaces.
- The whole file is rewritten on every change, which is fine for small data and slow for large data.
- Saving does not call `fsync`, so a sudden power loss can still lose the latest change.
- Expired keys are found by scanning all keys with an expiry on every command.
- It can only be used from the terminal for now.

## Roadmap

- [ ] TCP server and client, so other programs can connect
- [ ] Several clients at once (threads and locking)
- [ ] Speed measurements and a faster way of saving

Built by Karna Patel.