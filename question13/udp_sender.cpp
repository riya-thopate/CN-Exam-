#include <iostream>
#include <fstream>
#include <string>
#include <winsock2.h>
using namespace std;

#define PORT 5010
#define CHUNK_SIZE 1000
#define MAX_RETRIES 10

bool sendPacket(SOCKET sock, sockaddr_in &server,
                string packet, int expected)
{
    for (int attempt = 0; attempt < MAX_RETRIES; attempt++)
    {
        sendto(sock, packet.c_str(), packet.size(), 0,
               (sockaddr*)&server, sizeof(server));

        char buffer[100];

        sockaddr_in from{};
        int fromSize = sizeof(from);

        int n = recvfrom(sock, buffer, sizeof(buffer), 0,
                         (sockaddr*)&from, &fromSize);

        if (n > 0)
        {
            string ack(buffer, n);

            if (ack == "A " + to_string(expected))
                return true;
        }
    }

    return false;
}

int main()
{
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);

    // Set acknowledgement timeout
    DWORD timeout = 1000;

    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO,
               (char*)&timeout, sizeof(timeout));

    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);

    string ip, path;

    cout << "Enter receiver IP address: ";
    cin >> ip;
    cin.ignore();

    cout << "Enter file path: ";
    getline(cin, path);

    server.sin_addr.s_addr = inet_addr(ip.c_str());

    ifstream file(path, ios::binary | ios::ate);

    if (!file)
    {
        cout << "File not found!\n";
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    unsigned long long fileSize = file.tellg();
    file.seekg(0, ios::beg);

    size_t slash = path.find_last_of("\\/");
    string filename = (slash == string::npos)
                      ? path : path.substr(slash + 1);

    // Send file information
    string info = "F " + to_string(fileSize) +
                  " " + filename + "\n";

    if (!sendPacket(sock, server, info, 0))
    {
        cout << "Receiver did not acknowledge file information.\n";
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    char buffer[CHUNK_SIZE];
    int seq = 1;
    unsigned long long sent = 0;
    bool success = true;

    while (sent < fileSize)
    {
        file.read(buffer, CHUNK_SIZE);
        int n = (int)file.gcount();

        if (n <= 0)
        {
            success = false;
            break;
        }

        string data(buffer, n);

        string packet = "D " + to_string(seq) +
                        " " + to_string(n) + "\n" + data;

        if (!sendPacket(sock, server, packet, seq))
        {
            success = false;
            break;
        }

        sent += n;
        seq++;
    }

    file.close();

    if (success)
    {
        string endPacket = "E " + to_string(seq) + "\n";

        success = sendPacket(sock, server, endPacket, seq);
    }

    if (success)
        cout << "File transferred successfully!\n";
    else
        cout << "File transfer failed or timed out.\n";

    closesocket(sock);
    WSACleanup();

    return 0;
}