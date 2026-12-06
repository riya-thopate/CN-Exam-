#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <thread>
#include <atomic>
#include <string>

using namespace std;

#pragma comment(lib, "ws2_32.lib")

atomic<bool> running(true);

// Receiving messages
void receiveMessages(SOCKET sock)
{
    char buffer[1024];

    while (running)
    {
        int bytes = recv(sock, buffer, sizeof(buffer) - 1, 0);

        if (bytes <= 0)
        {
            cout << "\nPeer disconnected.\n";
            running = false;
            break;
        }

        buffer[bytes] = '\0';

        cout << "\nPeer: " << buffer << endl;
        cout << "You: ";
        cout.flush();
    }
}

int main()
{
    WSADATA wsa;

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
    {
        cout << "Winsock initialization failed!";
        return 1;
    }

    SOCKET sock;
    SOCKET server;

    int choice;
    int port = 5000;

    cout << "\n===== MULTITHREADED TCP CHAT =====\n";
    cout << "1. Host Chat\n";
    cout << "2. Join Chat\n";
    cout << "Enter choice: ";
    cin >> choice;

    if (choice == 1)
    {
        server = socket(AF_INET, SOCK_STREAM, 0);

        sockaddr_in address{};

        address.sin_family = AF_INET;
        address.sin_port = htons(port);
        address.sin_addr.s_addr = INADDR_ANY;

        if (bind(server, (sockaddr*)&address,
                 sizeof(address)) == SOCKET_ERROR)
        {
            cout << "Bind failed!";
            closesocket(server);
            WSACleanup();
            return 1;
        }

        listen(server, 1);

        cout << "\nWaiting for peer connection...\n";

        sock = accept(server, NULL, NULL);

        closesocket(server);

        if (sock == INVALID_SOCKET)
        {
            cout << "Connection failed!";
            WSACleanup();
            return 1;
        }

        cout << "Peer connected successfully!\n";
    }

    else if (choice == 2)
    {
        char ip[50];

        cout << "Enter Host IP Address: ";
        cin >> ip;

        sock = socket(AF_INET, SOCK_STREAM, 0);

        sockaddr_in address{};

        address.sin_family = AF_INET;
        address.sin_port = htons(port);

        inet_pton(AF_INET, ip, &address.sin_addr);

        if (connect(sock, (sockaddr*)&address,
                    sizeof(address)) == SOCKET_ERROR)
        {
            cout << "Connection failed!\n";
            closesocket(sock);
            WSACleanup();
            return 1;
        }

        cout << "\nConnected to peer successfully!\n";
    }

    else
    {
        cout << "Invalid choice!";
        WSACleanup();
        return 1;
    }

    // Separate receiving thread
    thread receiver(receiveMessages, sock);

    cout << "\nChat Started! Type /exit to leave.\n";

    string message;

    while (running)
    {
        cout << "You: ";

        if (!getline(cin >> ws, message))
            break;

        if (message == "/exit")
            break;

        if (message.empty())
            continue;

        if (send(sock, message.c_str(),
                 (int)message.length(), 0) == SOCKET_ERROR)
        {
            cout << "Message sending failed!\n";
            break;
        }
    }

    running = false;

    shutdown(sock, SD_BOTH);
    closesocket(sock);

    receiver.join();

    WSACleanup();

    cout << "\nChat closed successfully!\n";

    return 0;
}