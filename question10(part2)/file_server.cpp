#include <iostream>
#include <fstream>
#include <string>
#include <winsock2.h>
using namespace std;

#define PORT 5007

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

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in serverAddress{};
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(PORT);
    serverAddress.sin_addr.s_addr = INADDR_ANY;

    bind(serverSocket, (sockaddr*)&serverAddress,
         sizeof(serverAddress));

    listen(serverSocket, 5);

    cout << "File server waiting for client...\n";

    sockaddr_in clientAddress{};
    int clientSize = sizeof(clientAddress);

    SOCKET clientSocket = accept(serverSocket,
        (sockaddr*)&clientAddress, &clientSize);

    cout << "Client connected!\n";

    string filename, sizeText;

    if (!receiveLine(clientSocket, filename) ||
        !receiveLine(clientSocket, sizeText))
    {
        cout << "Failed to receive file information.\n";
        closesocket(clientSocket);
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    unsigned long long fileSize;

    try
    {
        fileSize = stoull(sizeText);
    }
    catch (...)
    {
        cout << "Invalid file size.\n";
        closesocket(clientSocket);
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    ofstream file("received_file.bin", ios::binary);

    if (!file)
    {
        cout << "Cannot create output file.\n";
        closesocket(clientSocket);
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    char buffer[4096];
    unsigned long long received = 0;

    while (received < fileSize)
    {
        int amount = (fileSize - received > sizeof(buffer))
                     ? sizeof(buffer)
                     : (int)(fileSize - received);

        int n = recv(clientSocket, buffer, amount, 0);

        if (n <= 0)
            break;

        file.write(buffer, n);
        received += n;
    }

    file.close();

    if (received == fileSize)
    {
        cout << "File received successfully!\n";
        cout << "Saved as: received_file.bin\n";
        string reply = "File received successfully!";
        send(clientSocket, reply.c_str(), reply.size(), 0);
    }
    else
    {
        cout << "File transfer incomplete.\n";
    }

    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    return 0;
}