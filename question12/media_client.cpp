#include <iostream>
#include <fstream>
#include <string>
#include <winsock2.h>
using namespace std;

#define PORT 5009

bool sendAll(SOCKET s, const char* data, int length)
{
    int sent = 0;

    while (sent < length)
    {
        int n = send(s, data + sent, length - sent, 0);

        if (n <= 0)
            return false;

        sent += n;
    }

    return true;
}

bool receiveLine(SOCKET s, string &line)
{
    line.clear();
    char ch;

    while (true)
    {
        int n = recv(s, &ch, 1, 0);

        if (n <= 0)
            return false;

        if (ch == '\n')
            return true;

        line += ch;
    }
}

int main()
{
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(clientSocket, (sockaddr*)&server,
                sizeof(server)) == SOCKET_ERROR)
    {
        cout << "Connection Failed!\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Connected to Media Server!\n";

    string path;

    cout << "Enter audio/video file path: ";
    getline(cin, path);

    ifstream file(path, ios::binary | ios::ate);

    if (!file)
    {
        cout << "File not found!\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    unsigned long long fileSize = file.tellg();
    file.seekg(0, ios::beg);

    string filename = path.substr(path.find_last_of("\\/") == string::npos
                                  ? 0
                                  : path.find_last_of("\\/") + 1);

    string header = filename + "\n" +
                    to_string(fileSize) + "\n";

    if (!sendAll(clientSocket, header.c_str(),
                 (int)header.size()))
    {
        cout << "Failed to send file information.\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    char buffer[4096];
    unsigned long long sent = 0;
    bool success = true;

    while (sent < fileSize)
    {
        file.read(buffer, sizeof(buffer));
        int n = (int)file.gcount();

        if (n <= 0 || !sendAll(clientSocket, buffer, n))
        {
            success = false;
            break;
        }

        sent += n;
    }

    file.close();

    if (success && sent == fileSize)
    {
        cout << "File sent successfully!\n";

        string response;

        if (receiveLine(clientSocket, response))
            cout << "Server: " << response;
    }
    else
    {
        cout << "File transfer incomplete.\n";
    }

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}