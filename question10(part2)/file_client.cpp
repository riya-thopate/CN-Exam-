#include <iostream>
#include <fstream>
#include <string>
#include <winsock2.h>
using namespace std;

#define PORT 5007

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

int main()
{
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in serverAddress{};
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(PORT);
    serverAddress.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(clientSocket, (sockaddr*)&serverAddress,
                sizeof(serverAddress)) == SOCKET_ERROR)
    {
        cout << "Connection failed!\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Connected to file server!\n";

    string path;
    cout << "Enter file path: ";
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

    string filename = path.substr(path.find_last_of("\\/") + 1);

    string header = filename + "\n" +
                    to_string(fileSize) + "\n";

    if (!sendAll(clientSocket, header.c_str(), header.size()))
    {
        cout << "Failed to send file information.\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    char buffer[4096];
    unsigned long long sent = 0;

    while (sent < fileSize)
    {
        file.read(buffer, sizeof(buffer));
        int n = (int)file.gcount();

        if (n <= 0 || !sendAll(clientSocket, buffer, n))
            break;

        sent += n;
    }

    file.close();

    if (sent == fileSize)
    {
        cout << "File sent successfully!\n";

        char reply[1024] = {0};
        int n = recv(clientSocket, reply, sizeof(reply), 0);

        if (n > 0)
            cout << "Server: " << string(reply, n) << endl;
    }
    else
    {
        cout << "File transfer incomplete.\n";
    }

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}