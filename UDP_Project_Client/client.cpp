#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <string>
#include <vector>
#include <conio.h>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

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

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);

    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(20000);
    inet_pton(AF_INET, "127.0.0.1", &serverAddr.sin_addr);

    cout << "Enter username: ";
    string username;
    getline(cin, username);

    string joinMsg = "JOIN|" + username;
    sendto(sock, joinMsg.c_str(), joinMsg.size(), 0, (sockaddr*)&serverAddr, sizeof(serverAddr));

    string inputBuffer = "";

    while (true) {
        fd_set readfds;
        FD_ZERO(&readfds);
        FD_SET(sock, &readfds);

        timeval tv;
        tv.tv_sec = 0;
        tv.tv_usec = 50000;

        select(0, &readfds, NULL, NULL, &tv);

        if (FD_ISSET(sock, &readfds)) {
            char buffer[4096];
            sockaddr_in from;
            int fromlen = sizeof(from);
            int bytes = recvfrom(sock, buffer, 4096, 0, (sockaddr*)&from, &fromlen);
            if (bytes > 0) {
                string msg(buffer, bytes);
                vector<string> parts = split(msg, '|');

                if (parts[0] == "USERLIST") {
                    cout << "Online: " << parts[1] << endl;
                }
                else if (parts[0] == "MSG") {
                    cout << parts[1] << ": " << parts[2] << endl;
                }
                else if (parts[0] == "ERROR") {
                    cout << "Error: " << parts[1] << endl;
                }
            }
        }

        while (_kbhit()) {
            char c = _getch();
            if (c == '\r') {
                cout << endl;

                if (inputBuffer == "leave") {
                    string leaveMsg = "LEAVE|" + username;
                    sendto(sock, leaveMsg.c_str(), leaveMsg.size(), 0, (sockaddr*)&serverAddr, sizeof(serverAddr));
                    closesocket(sock);
                    WSACleanup();
                    return 0;
                }
                else if (inputBuffer == "users") {
                    string m = "USERS";
                    sendto(sock, m.c_str(), m.size(), 0, (sockaddr*)&serverAddr, sizeof(serverAddr));
                }
                else if (inputBuffer.rfind("to ", 0) == 0) {
                    vector<string> parts = split(inputBuffer, ' ');
                    int msgIndex = -1;
                    for (int i = 0; i < parts.size(); i++) {
                        if (parts[i] == "msg") {
                            msgIndex = i;
                            break;
                        }
                    }
                    if (msgIndex != -1) {
                        if (parts[1] == "all") {
                            string message;
                            for (int i = msgIndex + 1; i < parts.size(); i++) {
                                message += parts[i];
                                if (i < parts.size() - 1) message += " ";
                            }
                            string m = "MSGALL|" + username + "|" + message;
                            sendto(sock, m.c_str(), m.size(), 0, (sockaddr*)&serverAddr, sizeof(serverAddr));
                        } else {
                            string recips;
                            for (int i = 1; i < msgIndex; i++) {
                                recips += parts[i];
                                if (i < msgIndex - 1) recips += " ";
                            }
                            string message;
                            for (int i = msgIndex + 1; i < parts.size(); i++) {
                                message += parts[i];
                                if (i < parts.size() - 1) message += " ";
                            }
                            string m = "MSG|" + username + "|" + recips + "|" + message;
                            sendto(sock, m.c_str(), m.size(), 0, (sockaddr*)&serverAddr, sizeof(serverAddr));
                        }
                    }
                }

                inputBuffer.clear();
            }
            else {
                cout << c;
                inputBuffer.push_back(c);
            }
        }
    }

    closesocket(sock);
    WSACleanup();
    return 0;
}
