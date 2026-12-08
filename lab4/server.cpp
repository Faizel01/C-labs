
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

#include <iostream>
#include <string>
#include <thread>
#include <mutex>

#pragma comment(lib, "Ws2_32.lib")

using namespace std;

const int PORT = 9090;
mutex consoleMutex;

// Обработка подключения отдельного клиента
void handleClient(SOCKET clientSocket, sockaddr_in clientAddress)
{
    char buffer[1024];
    string receivedData;

    // Получаем данные до символа новой строки
    while (true)
    {
        int bytesReceived = recv(
            clientSocket,
            buffer,
            sizeof(buffer),
            0
        );

        if (bytesReceived <= 0)
            break;

        receivedData.append(buffer, bytesReceived);

        if (receivedData.find('\n') != string::npos)
            break;
    }

    {
        lock_guard<mutex> lock(consoleMutex);

        cout << "\n====================================\n";
        cout << "Received client connection\n";
        char clientIP[INET_ADDRSTRLEN];

        inet_ntop(
            AF_INET,
            &clientAddress.sin_addr,
            clientIP,
            INET_ADDRSTRLEN
        );

        cout << "IP of client: " << clientIP << "\n";

        cout << "Received system params:\n";
        cout << receivedData << endl;

        cout << "====================================\n";
    }

    closesocket(clientSocket);
}

int main()
{
    SetConsoleOutputCP(CP_UTF8);

    WSADATA wsaData;

    // Инициализация Winsock
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
    {
        cerr << "Error initializing Winsock\n";
        return 1;
    }

    // Создание TCP-сокета
    SOCKET serverSocket = socket(
        AF_INET,
        SOCK_STREAM,
        IPPROTO_TCP
    );

    if (serverSocket == INVALID_SOCKET)
    {
        cerr << "Error socket creation\n";
        WSACleanup();
        return 1;
    }

    // Настройка адреса сервера
    sockaddr_in serverAddress{};
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(PORT);
    serverAddress.sin_addr.s_addr = INADDR_ANY;

    // Привязка сокета к порту
    if (bind(
        serverSocket,
        (sockaddr*)&serverAddress,
        sizeof(serverAddress)
    ) == SOCKET_ERROR)
    {
        cerr << "Error bind: " << WSAGetLastError() << "\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    // Начало прослушивания
    if (listen(serverSocket, SOMAXCONN) == SOCKET_ERROR)
    {
        cerr << "Error listen\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "====================================\n";
    cout << "       TCP SERVER STARTED\n";
    cout << "====================================\n";
    cout << "Port: " << PORT << "\n";
    cout << "Waiting for clients...\n";

    // Бесконечный цикл приёма подключений
    while (true)
    {
        sockaddr_in clientAddress{};
        int clientSize = sizeof(clientAddress);

        SOCKET clientSocket = accept(
            serverSocket,
            (sockaddr*)&clientAddress,
            &clientSize
        );

        if (clientSocket == INVALID_SOCKET)
        {
            cerr << "Error accept\n";
            continue;
        }

        // Обрабатываем каждого клиента в отдельном потоке
        thread(
            handleClient,
            clientSocket,
            clientAddress
        ).detach();
    }

    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
