
#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

int main()
{
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    int choice;
    char input[100];

    cout << "DNS LOOKUP PROGRAM" << endl;
    cout << "1. Domain Name to IP Address" << endl;
    cout << "2. IP Address to Domain Name" << endl;

    cout << "Enter your choice: ";
    cin >> choice;

    cout << "Enter URL or IP Address: ";
    cin >> input;

    if (choice == 1)
    {
        struct hostent *host = gethostbyname(input);

        if (host != NULL)
        {
            struct in_addr **addr =
                (struct in_addr **)host->h_addr_list;

            cout << "IP Address: "
                 << inet_ntoa(*addr[0]) << endl;
        }
        else
        {
            cout << "Invalid Domain Name!" << endl;
        }
    }

    else if (choice == 2)
    {
        struct in_addr addr;

        inet_pton(AF_INET, input, &addr);

        struct hostent *host = gethostbyaddr(
            (char *)&addr,
            sizeof(addr),
            AF_INET
        );

        if (host != NULL)
        {
            cout << "Domain Name: "
                 << host->h_name << endl;
        }
        else
        {
            cout << "Hostname not found!" << endl;
        }
    }

    else
    {
        cout << "Invalid Choice!" << endl;
    }

    WSACleanup();

    return 0;
}
