#define WIN32_LEAN_AND_MEAN

#include <winsock2.h>
#include <ws2tcpip.h>

#include <iostream>
#include <string>
#include <thread>

namespace
{
    constexpr unsigned short ServerPort = 9000;
    constexpr int ReceiveBufferSize = 4096;

    // 确保把一条消息的所有字节全部发送出去。
    bool SendAll(
        SOCKET clientSocket,
        const char* data,
        int dataLength)
    {
        int totalSent = 0;

        while (totalSent < dataLength)
        {
            const int sentBytes = send(
                clientSocket,
                data + totalSent,
                dataLength - totalSent,
                0
            );

            if (sentBytes == SOCKET_ERROR)
            {
                std::cerr
                    << "send failed. Error code: "
                    << WSAGetLastError()
                    << std::endl;

                return false;
            }

            if (sentBytes == 0)
            {
                return false;
            }

            totalSent += sentBytes;
        }

        return true;
    }

    // 每个客户端连接由一个独立线程处理。
    void HandleClient(
        SOCKET clientSocket,
        sockaddr_in clientAddress)
    {
        char clientIp[INET_ADDRSTRLEN]{};

        const char* convertResult = inet_ntop(
            AF_INET,
            &clientAddress.sin_addr,
            clientIp,
            static_cast<socklen_t>(sizeof(clientIp))
        );

        if (convertResult == nullptr)
        {
            std::cout
                << "Client connected: unknown address"
                << std::endl;
        }
        else
        {
            std::cout
                << "Client connected: "
                << clientIp
                << ":"
                << ntohs(clientAddress.sin_port)
                << std::endl;
        }

        char receiveBuffer[ReceiveBufferSize]{};

        while (true)
        {
            const int receivedBytes = recv(
                clientSocket,
                receiveBuffer,
                ReceiveBufferSize,
                0
            );

            // 返回 0 表示客户端正常断开。
            if (receivedBytes == 0)
            {
                std::cout
                    << "Client disconnected normally."
                    << std::endl;

                break;
            }

            if (receivedBytes == SOCKET_ERROR)
            {
                std::cerr
                    << "recv failed. Error code: "
                    << WSAGetLastError()
                    << std::endl;

                break;
            }

            const std::string request(
                receiveBuffer,
                receiveBuffer + receivedBytes
            );

            std::cout
                << "Received from client: "
                << request
                << std::endl;

            std::string response;

            if (request == "PING")
            {
                response = "PONG";
            }
            else
            {
                response = "UNKNOWN";
            }

            const bool sendSucceeded = SendAll(
                clientSocket,
                response.data(),
                static_cast<int>(response.size())
            );

            if (!sendSucceeded)
            {
                break;
            }

            std::cout
                << "Sent to client: "
                << response
                << std::endl;
        }

        shutdown(clientSocket, SD_BOTH);
        closesocket(clientSocket);

        std::cout
            << "Client connection closed."
            << std::endl;
    }
}

int main()
{
    std::cout
        << "LanChat server is starting..."
        << std::endl;

    // 1. 初始化 Winsock 2.2。
    WSADATA wsaData{};

    const int startupResult = WSAStartup(
        MAKEWORD(2, 2),
        &wsaData
    );

    if (startupResult != 0)
    {
        std::cerr
            << "WSAStartup failed. Error code: "
            << startupResult
            << std::endl;

        return 1;
    }

    // 2. 创建 TCP 监听 Socket。
    SOCKET listenSocket = socket(
        AF_INET,
        SOCK_STREAM,
        IPPROTO_TCP
    );

    if (listenSocket == INVALID_SOCKET)
    {
        std::cerr
            << "socket failed. Error code: "
            << WSAGetLastError()
            << std::endl;

        WSACleanup();
        return 1;
    }

    // 允许服务端重启后尽快重新使用 9000 端口。
    BOOL reuseAddress = TRUE;

    const int optionResult = setsockopt(
        listenSocket,
        SOL_SOCKET,
        SO_REUSEADDR,
        reinterpret_cast<const char*>(
            &reuseAddress
            ),
        sizeof(reuseAddress)
    );

    if (optionResult == SOCKET_ERROR)
    {
        std::cerr
            << "setsockopt warning. Error code: "
            << WSAGetLastError()
            << std::endl;
    }

    // 3. 配置监听地址。
    sockaddr_in serverAddress{};

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(ServerPort);
    serverAddress.sin_addr.s_addr = htonl(INADDR_ANY);

    // 4. 绑定地址和端口。
    const int bindResult = bind(
        listenSocket,
        reinterpret_cast<sockaddr*>(
            &serverAddress
            ),
        sizeof(serverAddress)
    );

    if (bindResult == SOCKET_ERROR)
    {
        std::cerr
            << "bind failed. Error code: "
            << WSAGetLastError()
            << std::endl;

        closesocket(listenSocket);
        WSACleanup();

        return 1;
    }

    // 5. 开始监听。
    const int listenResult = listen(
        listenSocket,
        SOMAXCONN
    );

    if (listenResult == SOCKET_ERROR)
    {
        std::cerr
            << "listen failed. Error code: "
            << WSAGetLastError()
            << std::endl;

        closesocket(listenSocket);
        WSACleanup();

        return 1;
    }

    std::cout
        << "LanChat server is listening on 0.0.0.0:"
        << ServerPort
        << std::endl;

    std::cout
        << "Waiting for client connections..."
        << std::endl;

    // 6. 持续接受客户端连接。
    while (true)
    {
        sockaddr_in clientAddress{};

        int clientAddressLength =
            sizeof(clientAddress);

        SOCKET clientSocket = accept(
            listenSocket,
            reinterpret_cast<sockaddr*>(
                &clientAddress
                ),
            &clientAddressLength
        );

        if (clientSocket == INVALID_SOCKET)
        {
            std::cerr
                << "accept failed. Error code: "
                << WSAGetLastError()
                << std::endl;

            continue;
        }

        // 每个客户端使用一个独立线程，
        // 使服务端可以同时接受其他客户端。
        std::thread clientThread(
            HandleClient,
            clientSocket,
            clientAddress
        );

        clientThread.detach();
    }

    // 当前测试版本不会主动退出，
    // 因此正常情况下不会执行到这里。
    closesocket(listenSocket);
    WSACleanup();

    return 0;
}
