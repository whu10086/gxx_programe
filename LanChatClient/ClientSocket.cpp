#include "pch.h"
#include "ClientSocket.h"

#include <string>

void CClientSocket::OnConnect(int nErrorCode)
{
    if (nErrorCode != 0)
    {
        CString message;

        message.Format(
            L"连接服务端失败，错误码：%d",
            nErrorCode
        );

        AfxMessageBox(message);

        CAsyncSocket::OnConnect(nErrorCode);
        return;
    }

    AfxMessageBox(L"客户端已成功连接服务端。");

    const char request[] = "PING";

    const int sentBytes = Send(
        request,
        4
    );

    if (sentBytes == SOCKET_ERROR)
    {
        const int errorCode = GetLastError();

        if (errorCode != WSAEWOULDBLOCK)
        {
            CString message;

            message.Format(
                L"发送 PING 失败，错误码：%d",
                errorCode
            );

            AfxMessageBox(message);
        }
    }

    CAsyncSocket::OnConnect(nErrorCode);
}

void CClientSocket::OnReceive(int nErrorCode)
{
    if (nErrorCode != 0)
    {
        CAsyncSocket::OnReceive(nErrorCode);
        return;
    }

    char buffer[1024]{};

    const int receivedBytes = Receive(
        buffer,
        static_cast<int>(sizeof(buffer))
    );

    if (receivedBytes == SOCKET_ERROR)
    {
        const int errorCode = GetLastError();

        if (errorCode != WSAEWOULDBLOCK)
        {
            CString message;

            message.Format(
                L"接收数据失败，错误码：%d",
                errorCode
            );

            AfxMessageBox(message);
        }

        CAsyncSocket::OnReceive(nErrorCode);
        return;
    }

    if (receivedBytes > 0)
    {
        const std::string response(
            buffer,
            buffer + receivedBytes
        );

        if (response == "PONG")
        {
            AfxMessageBox(
                L"收到服务端响应：PONG\r\n"
                L"客户端与服务端双向通信成功！"
            );
        }
        else
        {
            AfxMessageBox(
                L"收到了服务端消息，但内容不是 PONG。"
            );
        }
    }

    CAsyncSocket::OnReceive(nErrorCode);
}

void CClientSocket::OnClose(int nErrorCode)
{
    TRACE(
        L"与服务端的连接已关闭，错误码：%d\n",
        nErrorCode
    );

    CAsyncSocket::OnClose(nErrorCode);
}
