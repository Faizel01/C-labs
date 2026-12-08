
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

#include <iostream>
#include <string>
#include <sstream>

#pragma comment(lib, "Ws2_32.lib")

using namespace std;

const char* SERVER_IP = "127.0.0.1";
const int PORT = 9090;

// Получение системных характеристик
string getSystemInfo()
{
    // Получение контекста устройства экрана
    HDC hdc = GetDC(NULL);

    if (hdc == NULL)
        return "";

    // Сбор параметров
    int captionHeight = GetSystemMetrics(SM_CYCAPTION);

    int keyboardPresent = (GetKeyboardType(0) != 0);

    int screenHeight = GetDeviceCaps(hdc, VERTRES);

    int fullScreenWidth = GetSystemMetrics(SM_CXFULLSCREEN);

    int monitorsCount = GetSystemMetrics(SM_CMONITORS);

    int horizontalDPI = GetDeviceCaps(hdc, LOGPIXELSX);

    // Освобождение контекста устройства
    ReleaseDC(NULL, hdc);

    // Формирование сообщения
    stringstream data;

    data << "Client: Client 1\n";
    data << "Height of window caption: "
        << captionHeight << " pixels\n";

    data << "Keyboard present: "
        << (keyboardPresent ? "Yes" : "No") << "\n";

    data << "Screen vertical resolution: "
        << screenHeight << " pixels\n";

    data << "Full screen width: "
        << fullScreenWidth << " pixels\n";

    data << "Connected monitors: "
        << monitorsCount << "\n";

    data << "Horizontal DPI: "
        << horizontalDPI << "\n";

    return data.str();
}

// Отправка всех данных с учётом возможной частичной отправки
bool sendAll(SOCKET sock, const string& data)
{
    size_t totalSent = 0;

    while (totalSent < data.size())
    {
        int sent = send(
            sock,
            data.c_str() + totalSent,
            static_cast<int>(data.size() - totalSent),
            0
        );

        if (sent == SOCKET_ERROR || sent == 0)
            return false;

        totalSent += sent;
    }

    return true;
}

int main()
{
    SetConsoleOutputCP(CP_UTF8);

    WSADATA wsaData;

    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
    {
        cout << "Winsock initialization error\n";
        return 1;
    }

    // Создание сокета
    SOCKET clientSocket = socket(
        AF_INET,
        SOCK_STREAM,
        IPPROTO_TCP
    );

    if (clientSocket == INVALID_SOCKET)
    {
        cout << "Socket creation error\n";
        WSACleanup();
        return 1;
    }

    // Настройка адреса сервера
    sockaddr_in serverAddress{};
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(PORT);

    inet_pton(
        AF_INET,
        SERVER_IP,
        &serverAddress.sin_addr
    );

    // Подключение к серверу
    if (connect(
        clientSocket,
        (sockaddr*)&serverAddress,
        sizeof(serverAddress)
    ) == SOCKET_ERROR)
    {
        cout << "Connection to server failed\n";

        closesocket(clientSocket);
        WSACleanup();

        return 1;
    }

    cout << "Connected to server successfully!\n";

    // Получение системных данных
    string systemInfo = getSystemInfo();

    if (systemInfo.empty())
    {
        cout << "Failed to get system information\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "\nSystem information:\n";
    cout << systemInfo;

    // Отправка данных серверу
    systemInfo += "\n";

    if (sendAll(clientSocket, systemInfo))
        cout << "\nData sent successfully!\n";
    else
        cout << "\nData sending error!\n";

    // Закрытие соединения
    shutdown(clientSocket, SD_SEND);
    closesocket(clientSocket);

    WSACleanup();

    system("pause");

    return 0;
}
