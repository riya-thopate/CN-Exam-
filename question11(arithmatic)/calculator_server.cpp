#include <iostream>
#include <winsock2.h>
#include <sstream>
#include <string>
using namespace std;

#define PORT 5008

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

int main()
{
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = INADDR_ANY;

    bind(serverSocket, (sockaddr*)&server, sizeof(server));

    listen(serverSocket, 5);

    cout << "Calculator Server Waiting...\n";

    sockaddr_in client{};
    int size = sizeof(client);

    SOCKET clientSocket = accept(serverSocket,
        (sockaddr*)&client, &size);

    cout << "Client Connected!\n";

    string request;

    while (receiveLine(clientSocket, request))
    {
        stringstream ss(request);

        char type, op;
        double a, b, result = 0;

        ss >> type >> op >> a;

        if (!ss)
            break;

        if (type == 'A')
        {
            ss >> b;

            if (!ss)
                break;

            switch (op)
            {
                case '+': result = a + b; break;
                case '-': result = a - b; break;
                case '*': result = a * b; break;

                case '/':
                    if (b == 0)
                    {
                        sendAll(clientSocket,
                                "Error: Division by zero\n");
                        continue;
                    }
                    result = a / b;
                    break;

                default:
                    sendAll(clientSocket,
                            "Error: Invalid operator\n");
                    continue;
            }
        }
        else
        {
            sendAll(clientSocket, "Error: Invalid request\n");
            continue;
        }

        string response = "Result = " + to_string(result) + "\n";

        sendAll(clientSocket, response);

        cout << request << " = " << result << endl;
    }

    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    return 0;
}