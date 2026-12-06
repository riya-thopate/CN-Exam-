#include <iostream>
#include <string>
#include <vector>
#include <winsock2.h>
using namespace std;

#define PORT 5005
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

    vector<bool> acked(TOTAL_FRAMES, false);
    vector<int> sent(TOTAL_FRAMES, 0);

    int base = 0;
    int nextSeq = 0;

    cout << "SELECTIVE REPEAT SENDER\n";

    while (base < TOTAL_FRAMES)
    {
        // Send frames within the window
        while (nextSeq < base + WINDOW_SIZE &&
               nextSeq < TOTAL_FRAMES)
        {
            string packet = "DATA|" + to_string(nextSeq)
                            + "|Frame" + to_string(nextSeq);

            sendto(s, packet.c_str(), packet.size(), 0,
                   (sockaddr*)&receiver, sizeof(receiver));

            cout << "Sent Frame: " << nextSeq << endl;

            sent[nextSeq] = 1;
            nextSeq++;
        }

        // Wait for acknowledgement
        fd_set readfds;
        FD_ZERO(&readfds);
        FD_SET(s, &readfds);

        timeval timeout;
        timeout.tv_sec = 2;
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

                    if (ackNo >= 0 && ackNo < TOTAL_FRAMES)
                    {
                        acked[ackNo] = true;
                        cout << "ACK received for Frame: "
                             << ackNo << endl;
                    }
                }
            }
        }
        else
        {
            cout << "\nTimeout! Retransmitting unacknowledged frames.\n";

            for (int i = base; i < nextSeq; i++)
            {
                if (!acked[i] && sent[i])
                {
                    string packet = "DATA|" + to_string(i)
                                    + "|Frame" + to_string(i);

                    sendto(s, packet.c_str(), packet.size(), 0,
                           (sockaddr*)&receiver, sizeof(receiver));

                    cout << "Retransmitted Frame: " << i << endl;
                }
            }
        }

        // Slide the sender window
        while (base < TOTAL_FRAMES && acked[base])
        {
            base++;
        }
    }

    cout << "\nAll frames acknowledged successfully!\n";

    closesocket(s);
    WSACleanup();

    return 0;
}