#include <iostream>
#include <string>
#include <winsock2.h>
using namespace std;

#define PORT 5004
#define TOTAL_FRAMES 8

int main()
{
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET s = socket(AF_INET, SOCK_DGRAM, 0);

    sockaddr_in server{}, sender{};

    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = INADDR_ANY;

    bind(s, (sockaddr*)&server, sizeof(server));

    int expected = 0;

    cout << "GO BACK N RECEIVER\n";
    cout << "Waiting for frames...\n";

    while (expected < TOTAL_FRAMES)
    {
        char buffer[1024] = {0};
        int senderSize = sizeof(sender);

        int n = recvfrom(s, buffer, sizeof(buffer), 0,
                         (sockaddr*)&sender, &senderSize);

        if (n <= 0)
            continue;

        string packet(buffer, n);

        if (packet.rfind("DATA|", 0) != 0)
            continue;

        size_t pos = packet.find('|', 5);

        if (pos == string::npos)
            continue;

        int seq = stoi(packet.substr(5, pos - 5));
        string data = packet.substr(pos + 1);

        cout << "\nReceived Frame: " << seq << endl;

        if (seq == expected)
        {
            cout << "Accepted: " << data << endl;
            expected++;
        }
        else
        {
            cout << "Out of order frame. Discarded.\n";
        }

        string ack = "ACK|" + to_string(expected - 1);

        sendto(s, ack.c_str(), ack.size(), 0,
               (sockaddr*)&sender, senderSize);

        cout << "Sent " << ack << endl;
    }

    cout << "\nAll frames received successfully!\n";

    closesocket(s);
    WSACleanup();

    return 0;
}