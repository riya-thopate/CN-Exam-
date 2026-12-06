#include <iostream>
#include <string>
#include <winsock2.h>
#include <sstream>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

unsigned char calculateCRC(string data)
{
    unsigned char crc = 0;

    for (unsigned char ch : data)
    {
        crc ^= ch;

        for (int i = 0; i < 8; i++)
        {
            if (crc & 0x80)
                crc = (crc << 1) ^ 0x07;
            else
                crc <<= 1;
        }
    }

    return crc;
}

int main()
{
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET s = socket(AF_INET, SOCK_DGRAM, 0);

    sockaddr_in server{}, sender{};
    server.sin_family = AF_INET;
    server.sin_port = htons(5001);
    server.sin_addr.s_addr = INADDR_ANY;

    bind(s, (sockaddr*)&server, sizeof(server));

    cout << "Waiting for packet...\n";

    char buffer[1024] = {0};
    int senderSize = sizeof(sender);

    int n = recvfrom(s, buffer, sizeof(buffer), 0,
                     (sockaddr*)&sender, &senderSize);

    if (n <= 0)
    {
        cout << "Packet reception failed.\n";
        closesocket(s);
        WSACleanup();
        return 1;
    }

    string packet(buffer, n);

    size_t pos = packet.rfind("|CRC=");

    if (pos == string::npos || packet.size() != pos + 7)
    {
        cout << "Invalid packet format!\n";
    }
    else
    {
        string message = packet.substr(0, pos);
        string crcText = packet.substr(pos + 5);

        unsigned int receivedCRC;
        stringstream ss;
        ss << hex << crcText;
        ss >> receivedCRC;

        unsigned int calculatedCRC = calculateCRC(message);

        cout << "\nReceived Message: " << message << endl;
        cout << "Received CRC: " << crcText << endl;
        cout << "Calculated CRC: " << hex
             << (int)calculatedCRC << endl;

        if (calculatedCRC == receivedCRC)
            cout << "\nNo Error Detected. Message Accepted.\n";
        else
            cout << "\nError Detected. Message Rejected.\n";
    }

    closesocket(s);
    WSACleanup();

    return 0;
}