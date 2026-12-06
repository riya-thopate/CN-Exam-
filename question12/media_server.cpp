#include <iostream>
#include <fstream>
#include <string>
#include <winsock2.h>
using namespace std;

#define PORT 5009

bool receiveLine(SOCKET s, string &line)
{
    line.clear();
    char ch;

    while (true)
    {
        int n = recv(s, &ch, 1, 0);

        if (n <= 0)
            return false;

        if (ch == '\n')
            return true;

        line += ch;
    }
}

bool sendAll(SOCKET s, const string &data)
{
    int sent = 0;

    while (sent < (int)data.size())
    {
        int n = send(s, data.c_str() + sent,
                     (int)data.size() - sent, 0);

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

    cout << "Media Server Waiting for Client...\n";

    while (true)
    {
        sockaddr_in client{};
        int size = sizeof(client);

        SOCKET clientSocket = accept(serverSocket,
            (sockaddr*)&client, &size);

        if (clientSocket == INVALID_SOCKET)
            continue;

        cout << "\nClient Connected!\n";

        string filename, sizeText;

        if (!receiveLine(clientSocket, filename) ||
            !receiveLine(clientSocket, sizeText))
        {
            cout << "Invalid file information.\n";
            closesocket(clientSocket);
            continue;
        }

        unsigned long long fileSize;

        try
        {
            fileSize = stoull(sizeText);
        }
        catch (...)
        {
            cout << "Invalid file size.\n";
            closesocket(clientSocket);
            continue;
        }

        // Prevent directory paths in the received filename.
        size_t pos = filename.find_last_of("\\/");
        if (pos != string::npos)
            filename = filename.substr(pos + 1);

        if (filename.empty())
        {
            cout << "Invalid filename.\n";
            closesocket(clientSocket);
            continue;
        }

        string outputName = "received_" + filename;

        ofstream file(outputName, ios::binary);

        if (!file)
        {
            cout << "Cannot create output file.\n";
            closesocket(clientSocket);
            continue;
        }

        char buffer[4096];
        unsigned long long received = 0;
        bool success = true;

        while (received < fileSize)
        {
            int amount = (fileSize - received > sizeof(buffer))
                         ? sizeof(buffer)
                         : (int)(fileSize - received);

            int n = recv(clientSocket, buffer, amount, 0);

            if (n <= 0)
            {
                success = false;
                break;
            }

            file.write(buffer, n);
            received += n;
        }

        file.close();

        if (success && received == fileSize)
        {
            cout << "File received successfully!\n";
            cout << "Saved as: " << outputName << endl;

            sendAll(clientSocket, "TRANSFER SUCCESS\n");
        }
        else
        {
            cout << "File transfer incomplete.\n";
            sendAll(clientSocket, "TRANSFER FAILED\n");
        }

        closesocket(clientSocket);
    }

    closesocket(serverSocket);
    WSACleanup();

    return 0;
}