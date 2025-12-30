#pragma once
#include <afxwin.h>
#include <afxsock.h> // Include for SOCKET definition
#include <vector>
#include <string>
#include <thread>
#include <atomic>

// Simple socket client for Frontend -> OMS communication
class SocketClient {
public:
    SocketClient() : m_socket(INVALID_SOCKET), m_running(false) {}
    ~SocketClient() { Disconnect(); }
    
    bool Connect(const std::string& ip, int port);
    void Disconnect();
    bool SendOrder(const std::string& orderJson);
    
private:
    void ReceiveLoop();

    SOCKET m_socket;
    std::thread m_recvThread;
    std::atomic<bool> m_running;
};

class CTradingView : public CWnd
{
public:
    CTradingView();
    virtual ~CTradingView();
    
    BOOL Create(DWORD dwStyle, const RECT& rect, CWnd* pParentWnd, UINT nID);

protected:
    afx_msg void OnPaint();
    afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg void OnBtnSubmit();
    
    DECLARE_MESSAGE_MAP()

private:
    // UI Elements
    CStatic m_lblSymbol;
    CEdit m_editSymbol;
    
    CStatic m_lblQty;
    CEdit m_editQty;
    
    CStatic m_lblPrice;
    CEdit m_editPrice;
    
    CButton m_btnBuy;
    CButton m_btnSell;
    CButton m_btnSubmit;
    
    CListCtrl m_orderBookGrid;
    CListCtrl m_tradeBlotter;
    
    SocketClient m_client;
};
