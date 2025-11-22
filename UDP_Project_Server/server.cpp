#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

unordered_map<string, sockaddr_in> onlineUsers;

vector<string> split(const string& s, char delimiter) {
    vector<string> parts;
    string part;
    for (char c : s) {
        if (c == delimiter) {
            parts.push_back(part);
            part.clear();
        } else {
            part.push_back(c);
        }
    }
    parts.push_back(part);
    return parts;
}

void sendMessage(SOCKET sock, const string& msg, const sockaddr_in& addr) {
    sendto(sock, msg.c_str(), msg.size(), 0, (sockaddr*)&addr, sizeof(addr));
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET serverSock = socket(AF_INET, SOCK_DGRAM, 0);

    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(20000);

    bind(serverSock, (sockaddr*)&serverAddr, sizeof(serverAddr));

    char buffer[4096];

    while (true) {
        sockaddr_in clientAddr;
        int clientLen = sizeof(clientAddr);

        int bytes = recvfrom(serverSock, buffer, 4096, 0, (sockaddr*)&clientAddr, &clientLen);
        if (bytes <= 0) continue;

        string data(buffer, bytes);
        vector<string> parts = split(data, '|');

        if (parts[0] == "JOIN") {
            string username = parts[1];
            onlineUsers[username] = clientAddr;
        }
        else if (parts[0] == "USERS") {
            string list = "USERLIST|";
            for (auto& p : onlineUsers) list += p.first + " ";
            sendMessage(serverSock, list, clientAddr);
        }
        else if (parts[0] == "MSG") {
            string sender = parts[1];
            vector<string> recipients = split(parts[2], ' ');
            string message = parts[3];

            for (auto& r : recipients) {
                if (r == sender) continue;
                if (!onlineUsers.count(r)) {
                    string err = "ERROR|" + r + " is not online";
                    sendMessage(serverSock, err, clientAddr);
                    continue;
                }
                sendMessage(serverSock, "MSG|" + sender + "|" + message, onlineUsers[r]);
            }
        }
        else if (parts[0] == "MSGALL") {
            string sender = parts[1];
            string message = parts[2];

            for (auto& p : onlineUsers) {
                if (p.first == sender) continue;
                sendMessage(serverSock, "MSG|" + sender + "|" + message, p.second);
            }
        }
        else if (parts[0] == "LEAVE") {
            string username = parts[1];
            onlineUsers.erase(username);
        }
    }

    closesocket(serverSock);
    WSACleanup();
    return 0;
}
