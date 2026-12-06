#include <iostream>
#include <winsock2.h>
#include <string>
using namespace std;

#define PORT 5006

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

    cout << "Server waiting for client...\n";

    sockaddr_in clientAddress{};
    int clientSize = sizeof(clientAddress);

    SOCKET clientSocket = accept(serverSocket,
        (sockaddr*)&clientAddress, &clientSize);

    cout << "Client connected!\n";

    char buffer[1024] = {0};

    int bytes = recv(clientSocket, buffer,
                     sizeof(buffer), 0);

    if (bytes > 0)
    {
        cout << "Client says: " << string(buffer, bytes) << endl;
    }

    string reply = "Hello from Server!";
    send(clientSocket, reply.c_str(), reply.size(), 0);

    cout << "Reply sent to client.\n";

    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    return 0;
}