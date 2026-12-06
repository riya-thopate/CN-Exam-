
#include <iostream>
#include <string>
#include <winsock2.h>
using namespace std;

// Hamming (7,4) decoder
string decodeHamming(string code, bool &corrected)
{
    int b[8] = {0};

    for (int i = 1; i <= 7; i++)
        b[i] = code[i - 1] - '0';

    int s1 = b[1] ^ b[3] ^ b[5] ^ b[7];
    int s2 = b[2] ^ b[3] ^ b[6] ^ b[7];
    int s4 = b[4] ^ b[5] ^ b[6] ^ b[7];

    int errorPosition = s1 + 2 * s2 + 4 * s4;

    if (errorPosition != 0)
    {
        cout << "Error at bit position: "
             << errorPosition << endl;

        // Correct the identified bit
        b[errorPosition] ^= 1;
        corrected = true;
    }

    string data = "";
    data += char('0' + b[3]);
    data += char('0' + b[5]);
    data += char('0' + b[6]);
    data += char('0' + b[7]);

    return data;
}

int main()
{
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET receiver = socket(AF_INET, SOCK_DGRAM, 0);

    if (receiver == INVALID_SOCKET)
    {
        cout << "Socket creation failed!" << endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(5002);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (bind(receiver, (sockaddr*)&server,
             sizeof(server)) == SOCKET_ERROR)
    {
        cout << "Bind failed! Port may already be in use."
             << endl;
        closesocket(receiver);
        WSACleanup();
        return 1;
    }

    cout << "Receiver waiting for packet..." << endl;

    char buffer[2048];

    int bytes = recvfrom(receiver, buffer,
        sizeof(buffer) - 1, 0, NULL, NULL);

    if (bytes == SOCKET_ERROR)
    {
        cout << "Packet receiving failed!" << endl;
        closesocket(receiver);
        WSACleanup();
        return 1;
    }

    buffer[bytes] = '\0';
    string packet(buffer, bytes);

    if (packet.substr(0, 3) != "H1|")
    {
        cout << "Invalid packet format!" << endl;
    }
    else
    {
        string encoded = packet.substr(3);

        if (encoded.empty() || encoded.size() % 14 != 0)
        {
            cout << "Invalid encoded data!" << endl;
        }
        else
        {
            bool corrected = false;
            string original = "";

            cout << "\nReceived encoded data:\n";
            cout << encoded << endl;

            for (char bit : encoded)
            {
                if (bit != '0' && bit != '1')
                {
                    cout << "Invalid binary data!" << endl;
                    closesocket(receiver);
                    WSACleanup();
                    return 1;
                }
            }

            for (int i = 0; i < (int)encoded.size(); i += 14)
            {
                string first = encoded.substr(i, 7);
                string second = encoded.substr(i + 7, 7);

                string high = decodeHamming(first, corrected);
                string low = decodeHamming(second, corrected);

                string binary = high + low;

                int value = 0;

                for (char bit : binary)
                    value = value * 2 + (bit - '0');

                original += char(value);
            }

            cout << "\nDecoded message: " << original << endl;

            if (corrected)
                cout << "Result: Single-bit error detected and corrected!"
                     << endl;
            else
                cout << "Result: No error detected!" << endl;
        }
    }

    closesocket(receiver);
    WSACleanup();

    return 0;
}
