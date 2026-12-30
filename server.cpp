// Mini Redis server: clients connect over TCP and send one command per line.
// Windows version (uses Winsock).
#include <winsock2.h>
#include <ws2tcpip.h>

#include <iostream>
#include <string>

#include "redis.hpp"

const std::string DATA_FILE = "data.txt";
const unsigned short PORT = 6380;
const size_t MAX_LINE = 64 * 1024;

// send() may send only part of the data, so keep sending until it is all gone.
bool send_all(SOCKET s, const std::string& text) {
    size_t sent = 0;
    while (sent < text.size()) {
        int n = send(s, text.data() + sent, static_cast<int>(text.size() - sent), 0);
        if (n == SOCKET_ERROR) return false;
        sent += static_cast<size_t>(n);
    }
    return true;
}

// Talks to one connected client until it disconnects or sends EXIT.
void serve_client(SOCKET client, Store& store, Expiry& expiry) {
    std::string pending;  // bytes received but not yet a complete line
    char buffer[1024];

    while (true) {
        int received = recv(client, buffer, sizeof(buffer), 0);
        if (received <= 0) return;  // 0 = client closed the connection, <0 = error
        pending.append(buffer, static_cast<size_t>(received));

        size_t newline;
        while ((newline = pending.find('\n')) != std::string::npos) {
            std::string line = pending.substr(0, newline);
            pending.erase(0, newline + 1);
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (line.empty()) continue;  // ignore blank lines

            bool changed = false;
            bool quit = false;
            std::string reply =
                execute(store, expiry, line, changed, quit, now_seconds());

            if (changed && !save(store, expiry, DATA_FILE)) {
                reply = "ERROR: could not save data";
            }
            if (quit) {
                send_all(client, "BYE\n");
                return;
            }
            if (!send_all(client, reply + "\n")) return;
        }

        if (pending.size() > MAX_LINE) return;  // a "line" this long is not a command
    }
}

// Creates a socket that listens on 127.0.0.1 (this PC only).
SOCKET make_listener() {
    SOCKET listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listener == INVALID_SOCKET) {
        std::cout << "Could not create a socket: " << WSAGetLastError() << "\n";
        return INVALID_SOCKET;
    }

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    address.sin_port = htons(PORT);

    if (bind(listener, reinterpret_cast<sockaddr*>(&address), sizeof(address)) ==
        SOCKET_ERROR) {
        std::cout << "bind failed: " << WSAGetLastError() << "\n";
        closesocket(listener);
        return INVALID_SOCKET;
    }
    if (listen(listener, SOMAXCONN) == SOCKET_ERROR) {
        std::cout << "listen failed: " << WSAGetLastError() << "\n";
        closesocket(listener);
        return INVALID_SOCKET;
    }
    return listener;
}

int main() {
    Store store;
    Expiry expiry;
    load(store, expiry, DATA_FILE);

    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        std::cout << "WSAStartup failed\n";
        return 1;
    }

    SOCKET listener = make_listener();
    if (listener == INVALID_SOCKET) {
        WSACleanup();
        return 1;
    }

    std::cout << "Mini Redis server listening on 127.0.0.1:" << PORT
              << " (press Ctrl + C to stop)\n";

    while (true) {
        SOCKET client = accept(listener, nullptr, nullptr);
        if (client == INVALID_SOCKET) {
            std::cout << "accept failed: " << WSAGetLastError() << "\n";
            break;
        }
        std::cout << "Client connected\n";
        serve_client(client, store, expiry);
        closesocket(client);
        std::cout << "Client disconnected\n";
    }

    closesocket(listener);
    WSACleanup();
    return 0;
}