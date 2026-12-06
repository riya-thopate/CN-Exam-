#include <iostream>
#include <string>
#include <vector>
#include <winsock2.h>
#include <ws2tcpip.h>
using namespace std;

#define PORT 5004
#define WINDOW_SIZE 4
#define TOTAL_FRAMES 8

int main()
{
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET s = socket(AF_INET, SOCK_DGRAM, 0);

    sockaddr_in receiver{};
    receiver.sin_family = AF_INET;
    receiver.sin_port = htons(PORT);
    receiver.sin_addr.s_addr = inet_addr("127.0.0.1");

    vector<string> frames = {
        "Frame0", "Frame1", "Frame2", "Frame3",
        "Frame4", "Frame5", "Frame6", "Frame7"
    };

    int base = 0;
    int nextSeq = 0;

    cout << "GO BACK N SENDER\n";

    while (base < TOTAL_FRAMES)
    {
        while (nextSeq < base + WINDOW_SIZE &&
               nextSeq < TOTAL_FRAMES)
        {
            string packet = "DATA|" + to_string(nextSeq)
                            + "|" + frames[nextSeq];

            sendto(s, packet.c_str(), packet.size(), 0,
                   (sockaddr*)&receiver, sizeof(receiver));

            cout << "Sent Frame: " << nextSeq << endl;
            nextSeq++;
        }

        fd_set readfds;
        FD_ZERO(&readfds);
        FD_SET(s, &readfds);

        timeval timeout;
        timeout.tv_sec = 3;
        timeout.tv_usec = 0;

        int result = select(0, &readfds, NULL, NULL, &timeout);

        if (result > 0)
        {
            char buffer[100] = {0};
            sockaddr_in from{};
            int fromLen = sizeof(from);

            int n = recvfrom(s, buffer, sizeof(buffer), 0,
                             (sockaddr*)&from, &fromLen);

            if (n > 0)
            {
                string ack(buffer, n);

                if (ack.rfind("ACK|", 0) == 0)
                {
                    int ackNo = stoi(ack.substr(4));

                    if (ackNo >= base && ackNo < nextSeq)
                    {
                        cout << "ACK received: " << ackNo << endl;
                        base = ackNo + 1;
                    }
                }
            }
        }
        else
        {
            cout << "\nTimeout! Go Back N retransmission.\n";

            nextSeq = base;
        }
    }

    cout << "\nAll frames transmitted successfully!\n";

    closesocket(s);
    WSACleanup();

    return 0;
}