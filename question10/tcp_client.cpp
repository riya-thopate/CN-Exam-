#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <string>
using namespace std;

#define PORT 5006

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

    cout << "Connected to server!\n";

    string message = "Hello from Client!";

    send(clientSocket, message.c_str(), message.size(), 0);

    char buffer[1024] = {0};

    int bytes = recv(clientSocket, buffer,
                     sizeof(buffer), 0);

    if (bytes > 0)
    {
        cout << "Server says: " << string(buffer, bytes) << endl;
    }

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}