#pragma once

#include <afxsock.h>

class CClientSocket final : public CAsyncSocket
{
public:
    CClientSocket() = default;
    ~CClientSocket() override = default;

protected:
    void OnConnect(int nErrorCode) override;
    void OnReceive(int nErrorCode) override;
    void OnClose(int nErrorCode) override;
};
