#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <thread>
#include <atomic>
#include <string>

using namespace std;

#pragma comment(lib, "ws2_32.lib")

atomic<bool> running(true);

void receiveMessages(SOCKET sock)
{
    char buffer[1024];

    sockaddr_in sender;
    int senderLength = sizeof(sender);

    while (running)
    {
        int bytes = recvfrom(
            sock,
            buffer,
            sizeof(buffer) - 1,
            0,
            (sockaddr*)&sender,
            &senderLength
        );

        if (bytes == SOCKET_ERROR)
        {
            int error = WSAGetLastError();

            if (error == WSAETIMEDOUT)
                continue;

            if (running)
                cout << "\nReceive error: " << error << endl;

            break;
        }

        buffer[bytes] = '\0';

        if (string(buffer) == "/exit")
        {
            cout << "\nPeer disconnected.\n";
            running = false;
            break;
        }

        char senderIP[INET_ADDRSTRLEN];

        inet_ntop(
            AF_INET,
            &sender.sin_addr,
            senderIP,
            sizeof(senderIP)
        );

        cout << "\nPeer (" << senderIP << "): "
             << buffer << endl;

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

    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);

    if (sock == INVALID_SOCKET)
    {
        cout << "Socket creation failed!";
        WSACleanup();
        return 1;
    }

    sockaddr_in localAddress{};

    int localPort, remotePort;
    char remoteIP[50];

    cout << "\n===== MULTITHREADED UDP CHAT =====\n";

    cout << "Enter your local port: ";
    cin >> localPort;

    cout << "Enter peer IP address: ";
    cin >> remoteIP;

    cout << "Enter peer port: ";
    cin >> remotePort;

    localAddress.sin_family = AF_INET;
    localAddress.sin_port = htons(localPort);
    localAddress.sin_addr.s_addr = INADDR_ANY;

    if (bind(sock, (sockaddr*)&localAddress,
             sizeof(localAddress)) == SOCKET_ERROR)
    {
        cout << "Bind failed! Error: "
             << WSAGetLastError() << endl;

        closesocket(sock);
        WSACleanup();
        return 1;
    }

    sockaddr_in remoteAddress{};

    remoteAddress.sin_family = AF_INET;
    remoteAddress.sin_port = htons(remotePort);

    if (inet_pton(AF_INET, remoteIP,
                  &remoteAddress.sin_addr) != 1)
    {
        cout << "Invalid IP address!" << endl;

        closesocket(sock);
        WSACleanup();
        return 1;
    }

    // Set receive timeout
    DWORD timeout = 500;

    setsockopt(
        sock,
        SOL_SOCKET,
        SO_RCVTIMEO,
        (char*)&timeout,
        sizeof(timeout)
    );

    cout << "\nUDP Socket Created Successfully!\n";
    cout << "Local Port: " << localPort << endl;
    cout << "Peer IP: " << remoteIP << endl;
    cout << "Peer Port: " << remotePort << endl;

    cout << "\nChat Started! Type /exit to leave.\n";

    // Receiving thread
    thread receiver(receiveMessages, sock);

    string message;

    // Sending messages
    while (running)
    {
        cout << "You: ";

        if (!getline(cin >> ws, message))
            break;

        if (message.empty())
            continue;

        int result = sendto(
            sock,
            message.c_str(),
            (int)message.length(),
            0,
            (sockaddr*)&remoteAddress,
            sizeof(remoteAddress)
        );

        if (result == SOCKET_ERROR)
        {
            cout << "Message sending failed!\n";
            break;
        }

        if (message == "/exit")
        {
            running = false;
            break;
        }
    }

    running = false;

    receiver.join();

    closesocket(sock);
    WSACleanup();

    cout << "\nChat closed successfully!\n";

    return 0;
}