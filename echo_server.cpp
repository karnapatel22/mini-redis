// A tiny echo server: whatever a client sends, it sends back.
// Windows version (uses Winsock).
#include <winsock2.h>
#include <ws2tcpip.h>

#include <iostream>

int main() {
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        std::cout << "WSAStartup failed\n";
        return 1;
    }

    SOCKET listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listener == INVALID_SOCKET) {
        std::cout << "Could not create a socket: " << WSAGetLastError() << "\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);  // 127.0.0.1: this PC only
    address.sin_port = htons(6380);

    if (bind(listener, reinterpret_cast<sockaddr*>(&address), sizeof(address)) ==
        SOCKET_ERROR) {
        std::cout << "bind failed: " << WSAGetLastError() << "\n";
        closesocket(listener);
        WSACleanup();
        return 1;
    }

    if (listen(listener, 1) == SOCKET_ERROR) {
        std::cout << "listen failed: " << WSAGetLastError() << "\n";
        closesocket(listener);
        WSACleanup();
        return 1;
    }

    std::cout << "Echo server waiting on 127.0.0.1:6380 ...\n";
    SOCKET client = accept(listener, nullptr, nullptr);  // waits for a client
    if (client == INVALID_SOCKET) {
        std::cout << "accept failed: " << WSAGetLastError() << "\n";
        closesocket(listener);
        WSACleanup();
        return 1;
    }
    std::cout << "A client connected.\n";

    char buffer[512];
    while (true) {
        int received = recv(client, buffer, sizeof(buffer), 0);
        if (received <= 0) break;  // 0 = client closed the connection, <0 = error
        send(client, buffer, received, 0);  // send the same bytes back
    }
    std::cout << "Client disconnected. Bye.\n";

    closesocket(client);
    closesocket(listener);
    WSACleanup();
    return 0;
}