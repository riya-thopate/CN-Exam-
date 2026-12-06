#include <iostream>
#include <winsock2.h>
#include <string>
using namespace std;

#define PORT 5008

bool sendAll(SOCKET s, const string &data)
{
    int sent = 0;

    while (sent < (int)data.size())
    {
        int n = send(s, data.c_str() + sent,
                     data.size() - sent, 0);

        if (n <= 0)
            return false;

        sent += n;
    }

    return true;
}

bool receiveLine(SOCKET s, string &data)
{
    data.clear();
    char ch;

    while (true)
    {
        int n = recv(s, &ch, 1, 0);

        if (n <= 0)
            return false;

        if (ch == '\n')
            return true;

        data += ch;
    }
}

int main()
{
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(clientSocket, (sockaddr*)&server,
                sizeof(server)) == SOCKET_ERROR)
    {
        cout << "Connection Failed!\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Connected to Calculator Server!\n";

    int choice;
    cout << "\n1. Arithmetic Calculator\n";
    cout << "2. Trigonometry Calculator\n";
    cout << "Enter choice: ";
    cin >> choice;

    string request;

    if (choice == 1)
    {
        double a, b;
        char op;

        cout << "Enter first number: ";
        cin >> a;

        cout << "Enter operator (+, -, *, /): ";
        cin >> op;

        cout << "Enter second number: ";
        cin >> b;

        request = "A " + string(1, op) + " " +
                  to_string(a) + " " +
                  to_string(b) + "\n";
    }
    else if (choice == 2)
    {
        int op;
        double angle;

        cout << "\n1. sin\n2. cos\n3. tan\n";
        cout << "Enter operation: ";
        cin >> op;

        cout << "Enter angle in degrees: ";
        cin >> angle;

        char symbol;

        if (op == 1)
            symbol = 'S';
        else if (op == 2)
            symbol = 'C';
        else if (op == 3)
            symbol = 'T';
        else
        {
            cout << "Invalid choice!\n";
            closesocket(clientSocket);
            WSACleanup();
            return 1;
        }

        request = "T " + string(1, symbol) + " " +
                  to_string(angle) + "\n";
    }
    else
    {
        cout << "Invalid choice!\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    if (!sendAll(clientSocket, request))
    {
        cout << "Sending failed!\n";
    }
    else
    {
        string response;

        if (receiveLine(clientSocket, response))
            cout << "\nServer Response: " << response << endl;
        else
            cout << "No response from server.\n";
    }

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}