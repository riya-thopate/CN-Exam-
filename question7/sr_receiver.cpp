#include <iostream>
#include <string>
#include <vector>
#include <winsock2.h>
using namespace std;

#define PORT 5005
#define TOTAL_FRAMES 8
#define WINDOW_SIZE 4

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

    vector<bool> received(TOTAL_FRAMES, false);

    int base = 0;

    cout << "SELECTIVE REPEAT RECEIVER\n";
    cout << "Waiting for frames...\n";

    while (base < TOTAL_FRAMES)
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

        if (seq >= base && seq < base + WINDOW_SIZE &&
            seq < TOTAL_FRAMES)
        {
            if (!received[seq])
            {
                received[seq] = true;
                cout << "Accepted: " << data << endl;
            }
            else
            {
                cout << "Duplicate frame received.\n";
            }

            string ack = "ACK|" + to_string(seq);

            sendto(s, ack.c_str(), ack.size(), 0,
                   (sockaddr*)&sender, senderSize);

            cout << "Sent " << ack << endl;

            while (base < TOTAL_FRAMES && received[base])
            {
                base++;
            }
        }
        else if (seq < base && seq < TOTAL_FRAMES)
        {
            // Re-acknowledge an already received frame
            string ack = "ACK|" + to_string(seq);

            sendto(s, ack.c_str(), ack.size(), 0,
                   (sockaddr*)&sender, senderSize);

            cout << "Duplicate frame. Sent " << ack << endl;
        }
        else
        {
            cout << "Frame outside receiver window. Discarded.\n";
        }
    }

    cout << "\nAll frames received successfully!\n";

    closesocket(s);
    WSACleanup();

    return 0;
}