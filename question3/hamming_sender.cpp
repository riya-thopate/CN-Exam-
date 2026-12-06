
#include <iostream>
#include <string>
#include <winsock2.h>
using namespace std;

// Hamming (7,4) encoder
string encodeHamming(string data)
{
    int d1 = data[0] - '0';
    int d2 = data[1] - '0';
    int d3 = data[2] - '0';
    int d4 = data[3] - '0';

    int p1 = d1 ^ d2 ^ d4;
    int p2 = d1 ^ d3 ^ d4;
    int p4 = d2 ^ d3 ^ d4;

    string code = "";
    code += char('0' + p1);
    code += char('0' + p2);
    code += char('0' + d1);
    code += char('0' + p4);
    code += char('0' + d2);
    code += char('0' + d3);
    code += char('0' + d4);

    return code;
}

int main()
{
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET sender = socket(AF_INET, SOCK_DGRAM, 0);

    if (sender == INVALID_SOCKET)
    {
        cout << "Socket creation failed!" << endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(5002);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    string message;
    cout << "Enter message: ";
    getline(cin, message);

    if (message.empty() || message.size() > 100)
    {
        cout << "Enter a message of 1 to 100 characters." << endl;
        closesocket(sender);
        WSACleanup();
        return 1;
    }

    string encoded = "";

    for (unsigned char ch : message)
    {
        string binary = "";

        for (int i = 7; i >= 0; i--)
            binary += char('0' + ((ch >> i) & 1));

        encoded += encodeHamming(binary.substr(0, 4));
        encoded += encodeHamming(binary.substr(4, 4));
    }

    cout << "\nHamming encoded data:\n";
    cout << encoded << endl;

    int choice;
    cout << "\n1. Send normal data";
    cout << "\n2. Send data with one-bit error";
    cout << "\nEnter choice: ";
    cin >> choice;

    if (choice != 1 && choice != 2)
    {
        cout << "Invalid choice!" << endl;
        closesocket(sender);
        WSACleanup();
        return 1;
    }

    // Introduce one bit error in the first codeword
    if (choice == 2)
    {
        encoded[0] = (encoded[0] == '0') ? '1' : '0';
        cout << "\nOne-bit error introduced!" << endl;
    }

    // Packet format: H1| followed by encoded bits
    string packet = "H1|" + encoded;

    int sent = sendto(sender, packet.c_str(),
        (int)packet.length(), 0,
        (sockaddr*)&server, sizeof(server));

    if (sent == SOCKET_ERROR)
        cout << "Packet sending failed!" << endl;
    else
    {
        cout << "\nEncoded packet sent successfully!" << endl;
        cout << "Packet data: " << packet << endl;
    }

    closesocket(sender);
    WSACleanup();

    return 0;
}
