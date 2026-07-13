#pragma once

#include "ClientSocket.h"

// LanChatClient 主对话框
class CLanChatClientDlg : public CDialogEx
{
public:
    explicit CLanChatClientDlg(
        CWnd* pParent = nullptr
    );

#ifdef AFX_DESIGN_TIME
    enum
    {
        IDD = IDD_LANCHATCLIENT_DIALOG
    };
#endif

protected:
    // MFC 数据交换
    void DoDataExchange(
        CDataExchange* pDX
    ) override;

    // 对话框初始化
    BOOL OnInitDialog() override;

    // 系统菜单事件
    afx_msg void OnSysCommand(
        UINT nID,
        LPARAM lParam
    );

    // 窗口绘制事件
    afx_msg void OnPaint();

    // 鼠标拖动最小化图标时获取光标
    afx_msg HCURSOR OnQueryDragIcon();

    DECLARE_MESSAGE_MAP()

private:
    // 主窗口图标
    HICON m_hIcon = nullptr;

    // 客户端异步 Socket
    CClientSocket m_clientSocket;
};
