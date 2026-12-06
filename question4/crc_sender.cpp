#include <iostream>
#include <string>
#include <winsock2.h>
#include <iomanip>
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

    sockaddr_in receiver{};
    receiver.sin_family = AF_INET;
    receiver.sin_port = htons(5001);
    receiver.sin_addr.s_addr = inet_addr("127.0.0.1");

    string message;
    cout << "Enter message: ";
    getline(cin, message);

    unsigned char crc = calculateCRC(message);

    stringstream ss;
    ss << uppercase << hex << setw(2) << setfill('0')
       << (int)crc;

    string packet = message + "|CRC=" + ss.str();

    int choice;
    cout << "1. Send normally\n2. Send with error\n";
    cout << "Enter choice: ";
    cin >> choice;

    if (choice == 2 && !message.empty())
    {
        packet[0] ^= 1;
    }

    sendto(s, packet.c_str(), packet.size(), 0,
           (sockaddr*)&receiver, sizeof(receiver));

    cout << "\nPacket sent: " << packet << endl;

    closesocket(s);
    WSACleanup();

    return 0;
}