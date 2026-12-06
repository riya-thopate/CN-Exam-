#include <iostream>
#include <fstream>
#include <string>
#include <winsock2.h>
using namespace std;

#define PORT 5010
#define BUFFER_SIZE 1200

int main()
{
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);

    sockaddr_in server{}, client{};
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = INADDR_ANY;

    bind(sock, (sockaddr*)&server, sizeof(server));

    cout << "UDP Receiver Waiting...\n";

    char buffer[BUFFER_SIZE];

    while (true)
    {
        int clientSize = sizeof(client);

        int n = recvfrom(sock, buffer, BUFFER_SIZE, 0,
                         (sockaddr*)&client, &clientSize);

        if (n <= 0)
            continue;

        string packet(buffer, n);

        // Receive file information
        if (packet.substr(0, 2) == "F ")
        {
            size_t pos = packet.find('\n');

            if (pos == string::npos)
                continue;

            string info = packet.substr(2, pos - 2);
            size_t space = info.find(' ');

            if (space == string::npos)
                continue;

            unsigned long long fileSize =
                stoull(info.substr(0, space));

            string filename = info.substr(space + 1);

            size_t slash = filename.find_last_of("\\/");
            if (slash != string::npos)
                filename = filename.substr(slash + 1);

            if (filename.empty())
                continue;

            string output = "received_" + filename;

            ofstream file(output, ios::binary);

            if (!file)
            {
                cout << "Cannot create output file.\n";
                continue;
            }

            cout << "\nReceiving: " << filename << endl;

            string ack = "A 0";
            sendto(sock, ack.c_str(), ack.size(), 0,
                   (sockaddr*)&client, clientSize);

            unsigned long long received = 0;
            int expectedSeq = 1;
            bool finished = false;

            while (!finished)
            {
                n = recvfrom(sock, buffer, BUFFER_SIZE, 0,
                             (sockaddr*)&client, &clientSize);

                if (n <= 0)
                    continue;

                packet.assign(buffer, n);

                size_t newline = packet.find('\n');

                if (newline == string::npos)
                    continue;

                string header = packet.substr(0, newline);
                string data = packet.substr(newline + 1);

                if (header.substr(0, 2) == "E ")
                {
                    int seq = stoi(header.substr(2));

                    if (seq == expectedSeq)
                    {
                        string endAck = "A " + to_string(seq);

                        sendto(sock, endAck.c_str(), endAck.size(), 0,
                               (sockaddr*)&client, clientSize);

                        finished = true;
                    }
                    continue;
                }

                if (header.substr(0, 2) != "D ")
                    continue;

                size_t space = header.find(' ', 2);

                if (space == string::npos)
                    continue;

                int seq = stoi(header.substr(2, space - 2));
                int length = stoi(header.substr(space + 1));

                if (length != (int)data.size())
                    continue;

                if (seq == expectedSeq)
                {
                    if (received + data.size() > fileSize)
                        break;

                    file.write(data.data(), data.size());

                    received += data.size();
                    expectedSeq++;
                }

                // ACK current or duplicate packet
                int ackSeq = expectedSeq - 1;
                string response = "A " + to_string(ackSeq);

                sendto(sock, response.c_str(), response.size(), 0,
                       (sockaddr*)&client, clientSize);
            }

            file.close();

            if (received == fileSize)
                cout << "File received successfully: "
                     << output << endl;
            else
                cout << "File transfer incomplete.\n";
        }
    }

    closesocket(sock);
    WSACleanup();

    return 0;
}