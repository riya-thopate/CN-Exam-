#include <iostream>
#include <string>
#include <winsock2.h>
using namespace std;

int main()
{
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET s = socket(AF_INET, SOCK_DGRAM, 0);

    sockaddr_in server{}, sender{};

    server.sin_family = AF_INET;
    server.sin_port = htons(5003);
    server.sin_addr.s_addr = INADDR_ANY;

    bind(s, (sockaddr*)&server, sizeof(server));

    int expectedSeq = 0;

    cout << "ONE BIT ARQ RECEIVER\n";
    cout << "Waiting for frames...\n";

    while (true)
    {
        char buffer[1024] = {0};
        int senderSize = sizeof(sender);

        int n = recvfrom(s, buffer, sizeof(buffer), 0,
                         (sockaddr*)&sender, &senderSize);

        if (n <= 0)
            continue;

        string frame(buffer, n);

        size_t pos = frame.find('|');

        if (pos == string::npos)
            continue;

        int seq = stoi(frame.substr(0, pos));
        string message = frame.substr(pos + 1);

        if (seq == expectedSeq)
        {
            cout << "\nFrame received: " << frame << endl;
            cout << "Message: " << message << endl;

            string ack = "ACK" + to_string(seq);

            sendto(s, ack.c_str(), ack.size(), 0,
                   (sockaddr*)&sender, senderSize);

            cout << "Sending " << ack << endl;

            expectedSeq = 1 - expectedSeq;
        }
        else
        {
            cout << "\nDuplicate frame received. Sending ACK again.\n";

            string ack = "ACK" + to_string(1 - expectedSeq);

            sendto(s, ack.c_str(), ack.size(), 0,
                   (sockaddr*)&sender, senderSize);
        }
    }

    closesocket(s);
    WSACleanup();

    return 0;
}