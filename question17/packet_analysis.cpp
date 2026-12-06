#include <iostream>
#include <fstream>
#include <iomanip>
#include <vector>
#include <string>
using namespace std;

// Read 16-bit big-endian value
unsigned short read16(const unsigned char* p)
{
    return (p[0] << 8) | p[1];
}

// Read 32-bit big-endian value
unsigned int read32(const unsigned char* p)
{
    return ((unsigned int)p[0] << 24) |
           ((unsigned int)p[1] << 16) |
           ((unsigned int)p[2] << 8) |
           p[3];
}

string macAddress(const unsigned char* p)
{
    char buffer[20];

    sprintf(buffer, "%02X:%02X:%02X:%02X:%02X:%02X",
            p[0], p[1], p[2], p[3], p[4], p[5]);

    return buffer;
}

string ipAddress(const unsigned char* p)
{
    return to_string(p[0]) + "." +
           to_string(p[1]) + "." +
           to_string(p[2]) + "." +
           to_string(p[3]);
}

int main()
{
    ifstream file("capture.pcap", ios::binary);

    if (!file)
    {
        cout << "Error: capture.pcap file not found!" << endl;
        return 1;
    }

    unsigned char globalHeader[24];

    file.read((char*)globalHeader, 24);

    if (file.gcount() != 24)
    {
        cout << "Invalid PCAP file!" << endl;
        return 1;
    }

    bool littleEndian;

    if (globalHeader[0] == 0xd4 &&
        globalHeader[1] == 0xc3)
        littleEndian = true;

    else if (globalHeader[0] == 0xa1 &&
             globalHeader[1] == 0xb2)
        littleEndian = false;

    else
    {
        cout << "Unsupported file format! Save as classic PCAP."
             << endl;
        return 1;
    }

    auto readPCAP32 = [&](const unsigned char* p)
    {
        if (littleEndian)
            return (unsigned int)p[0] |
                   ((unsigned int)p[1] << 8) |
                   ((unsigned int)p[2] << 16) |
                   ((unsigned int)p[3] << 24);

        return read32(p);
    };

    if (readPCAP32(globalHeader + 20) != 1)
    {
        cout << "Unsupported link type. Ethernet required."
             << endl;
        return 1;
    }

    cout << "\n===== PACKET ANALYSIS =====\n";

    int packetNumber = 0;
const int MAX_PACKETS = 20;

  while (packetNumber < MAX_PACKETS)
    {
        unsigned char packetHeader[16];

        file.read((char*)packetHeader, 16);

        if (file.gcount() == 0)
            break;

        if (file.gcount() != 16)
            break;

        unsigned int length =
            readPCAP32(packetHeader + 8);

        if (length > 65536)
        {
            cout << "Invalid packet length!" << endl;
            break;
        }

        vector<unsigned char> packet(length);

        file.read((char*)packet.data(), length);

        if ((unsigned int)file.gcount() != length)
            break;

        packetNumber++;

        if (length < 14)
            continue;

        cout << "\n\n========== PACKET "
             << packetNumber << " ==========\n";

        // 1. ETHERNET HEADER

        cout << "\n--- ETHERNET HEADER ---\n";

        cout << "Destination MAC: "
             << macAddress(packet.data()) << endl;

        cout << "Source MAC: "
             << macAddress(packet.data() + 6) << endl;

        unsigned short type =
            read16(packet.data() + 12);

        cout << "Ethernet Type: 0x"
             << hex << type << dec << endl;

        int offset = 14;

        // Handle VLAN tagged Ethernet frames
        while (type == 0x8100 || type == 0x88a8)
        {
            if (length < (unsigned int)(offset + 4))
                break;

            type = read16(packet.data() + offset + 2);
            offset += 4;
        }

        // 2. IP HEADER

        if (type != 0x0800 ||
            length < (unsigned int)(offset + 20))
        {
            cout << "IPv4 packet not found.\n";
            continue;
        }

        const unsigned char* ip =
            packet.data() + offset;

        int ipHeaderLength =
            (ip[0] & 0x0F) * 4;

        if ((ip[0] >> 4) != 4 ||
            ipHeaderLength < 20 ||
            length < (unsigned int)(offset + ipHeaderLength))
        {
            cout << "Invalid IP header.\n";
            continue;
        }

        cout << "\n--- IP HEADER ---\n";

        cout << "Version: " << (ip[0] >> 4) << endl;

        cout << "Header Length: "
             << ipHeaderLength << " bytes" << endl;

        cout << "Total Length: "
             << read16(ip + 2) << endl;

        cout << "TTL: " << (int)ip[8] << endl;

        cout << "Protocol: " << (int)ip[9] << endl;

        cout << "Source IP: "
             << ipAddress(ip + 12) << endl;

        cout << "Destination IP: "
             << ipAddress(ip + 16) << endl;

        unsigned short fragment =
            read16(ip + 6);

        if ((fragment & 0x1FFF) != 0)
        {
            cout << "Non-initial IP fragment; "
                 << "transport header not decoded.\n";
            continue;
        }

        const unsigned char* transport =
            ip + ipHeaderLength;

        unsigned int transportOffset =
            offset + ipHeaderLength;

        // 3. TCP HEADER

        if (ip[9] == 6)
        {
            cout << "\n--- TCP HEADER ---\n";

            if (length < transportOffset + 20)
                continue;

            int tcpHeaderLength =
                (transport[12] >> 4) * 4;

            if (tcpHeaderLength < 20 ||
                length < transportOffset +
                         (unsigned int)tcpHeaderLength)
            {
                cout << "Invalid TCP header.\n";
                continue;
            }

            cout << "Source Port: "
                 << read16(transport) << endl;

            cout << "Destination Port: "
                 << read16(transport + 2) << endl;

            cout << "Sequence Number: "
                 << read32(transport + 4) << endl;

            cout << "Acknowledgment Number: "
                 << read32(transport + 8) << endl;

            cout << "Header Length: "
                 << tcpHeaderLength << " bytes" << endl;

            cout << "Flags: 0x"
                 << hex << (int)transport[13]
                 << dec << endl;
        }

        // 4. UDP HEADER

        else if (ip[9] == 17)
        {
            cout << "\n--- UDP HEADER ---\n";

            if (length < transportOffset + 8)
                continue;

            cout << "Source Port: "
                 << read16(transport) << endl;

            cout << "Destination Port: "
                 << read16(transport + 2) << endl;

            cout << "Length: "
                 << read16(transport + 4) << endl;

            cout << "Checksum: 0x"
                 << hex << read16(transport + 6)
                 << dec << endl;
        }

        else
        {
            cout << "\nOther Transport Protocol\n";
        }
    }

    cout << "\nTotal Packets Analyzed: "
         << packetNumber << endl;

    file.close();

    return 0;
}