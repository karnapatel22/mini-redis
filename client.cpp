// Mini Redis client: connects to the server, sends commands, prints the replies.
// Windows version (uses Winsock).
#include <winsock2.h>
#include <ws2tcpip.h>

#include <cctype>
#include <iostream>
#include <sstream>
#include <string>

const char* const HOST = "127.0.0.1";
const unsigned short PORT = 6380;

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

// Reads from the socket until one complete line (ending in \n) has arrived.
// "leftover" keeps bytes that came after the newline, for the next call.
bool read_line(SOCKET s, std::string& leftover, std::string& line) {
    while (true) {
        size_t newline = leftover.find('\n');
        if (newline != std::string::npos) {
            line = leftover.substr(0, newline);
            leftover.erase(0, newline + 1);
            if (!line.empty() && line.back() == '\r') line.pop_back();
            return true;
        }
        char buffer[1024];
        int received = recv(s, buffer, sizeof(buffer), 0);
        if (received <= 0) return false;  // server closed the connection, or error
        leftover.append(buffer, static_cast<size_t>(received));
    }
}

// True if the first word of the typed line is EXIT (any capitals), like the server.
bool is_exit(const std::string& text) {
    std::istringstream words(text);
    std::string first;
    words >> first;
    for (char& c : first) {
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }
    return first == "EXIT";
}

SOCKET connect_to_server() {
    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == INVALID_SOCKET) {
        std::cout << "Could not create a socket: " << WSAGetLastError() << "\n";
        return INVALID_SOCKET;
    }

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(PORT);
    if (inet_pton(AF_INET, HOST, &address.sin_addr) != 1) {
        std::cout << "Bad server address\n";
        closesocket(s);
        return INVALID_SOCKET;
    }

    if (connect(s, reinterpret_cast<sockaddr*>(&address), sizeof(address)) ==
        SOCKET_ERROR) {
        std::cout << "Could not connect to " << HOST << ":" << PORT << " (error "
                  << WSAGetLastError() << "). Is server.exe running?\n";
        closesocket(s);
        return INVALID_SOCKET;
    }
    return s;
}

int main() {
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        std::cout << "WSAStartup failed\n";
        return 1;
    }

    SOCKET server = connect_to_server();
    if (server == INVALID_SOCKET) {
        WSACleanup();
        return 1;
    }

    std::cout << "Connected to Mini Redis at " << HOST << ":" << PORT
              << ". Type commands, EXIT to quit.\n";

    std::string leftover;
    std::string input;
    while (true) {
        std::cout << "> ";
        if (!std::getline(std::cin, input)) break;
        if (input.empty()) continue;  // the server ignores blank lines, so no reply

        if (!send_all(server, input + "\n")) {
            std::cout << "Lost connection to the server.\n";
            break;
        }

        std::string reply;
        if (!read_line(server, leftover, reply)) {
            std::cout << "The server closed the connection.\n";
            break;
        }
        std::cout << reply << "\n";

        if (is_exit(input)) break;
    }

    closesocket(server);
    WSACleanup();
    return 0;
}