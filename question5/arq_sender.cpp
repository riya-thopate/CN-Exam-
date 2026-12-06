#include <iostream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>
using namespace std;

int main()
{
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET s = socket(AF_INET, SOCK_DGRAM, 0);

    sockaddr_in receiver{};
    receiver.sin_family = AF_INET;
    receiver.sin_port = htons(5003);
    receiver.sin_addr.s_addr = inet_addr("127.0.0.1");

    int seq = 0;
    string message;

    cout << "ONE BIT ARQ SENDER\n";

    while (true)
    {
        cout << "\nEnter message (exit to stop): ";
        getline(cin, message);

        if (message == "exit")
            break;

        string frame = to_string(seq) + "|" + message;

        cout << "Sending Frame: " << frame << endl;

        bool acknowledged = false;

        while (!acknowledged)
        {
            sendto(s, frame.c_str(), frame.size(), 0,
                   (sockaddr*)&receiver, sizeof(receiver));

            cout << "Waiting for ACK...\n";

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

                    if (ack == "ACK" + to_string(seq))
                    {
                        cout << "ACK received: " << ack << endl;
                        acknowledged = true;
                    }
                }
            }
            else
            {
                cout << "Timeout! Retransmitting frame...\n";
            }
        }

        seq = 1 - seq;
    }

    closesocket(s);
    WSACleanup();

    return 0;
}