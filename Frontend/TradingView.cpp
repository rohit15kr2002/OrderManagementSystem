#include "TradingView.h"
#include <afxsock.h>
#include <atlconv.h>
#include <ws2tcpip.h>
#include <thread>
#include <iostream>

// --- SocketClient Implementation ---
bool SocketClient::Connect(const std::string& ip, int port) {
    AfxSocketInit();
    m_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (m_socket == INVALID_SOCKET) return false;
    
    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    inet_pton(AF_INET, ip.c_str(), &serverAddr.sin_addr);
    serverAddr.sin_port = htons(port);
    
    if (connect(m_socket, (SOCKADDR*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        closesocket(m_socket);
        return false;
    }
    
    // Start Receive Thread
    m_running = true;
    m_recvThread = std::thread(&SocketClient::ReceiveLoop, this);
    
    return true;
}

void SocketClient::Disconnect() {
    m_running = false;
    if (m_socket != INVALID_SOCKET) {
        closesocket(m_socket);
        m_socket = INVALID_SOCKET;
    }
    if (m_recvThread.joinable()) m_recvThread.join();
}

bool SocketClient::SendOrder(const std::string& orderJson) {
    if (m_socket == INVALID_SOCKET) return false;
    
    // Send in a separate thread to avoid blocking UI
    std::thread t([this, orderJson]() {
         std::string msg = orderJson + "\n";
         send(m_socket, msg.c_str(), msg.length(), 0);
    });
    t.detach();
    
    return true;
}

void SocketClient::ReceiveLoop() {
    char buffer[4096];
    while (m_running && m_socket != INVALID_SOCKET) {
        int bytes = recv(m_socket, buffer, 4096, 0);
        if (bytes > 0) {
            std::string msg(buffer, bytes);
            // In a real app, we would PostMessage to the Main Window
            // ::PostMessage(m_hWndTarget, WM_USER_UPDATE, ...);
            // For now, just logging to debug output
            OutputDebugStringA(("Recv: " + msg).c_str());
        } else if (bytes == 0 || bytes == SOCKET_ERROR) {
            m_running = false;
        }
    }
}

// --- CTradingView Implementation ---

BEGIN_MESSAGE_MAP(CTradingView, CWnd)
    ON_WM_PAINT()
    ON_WM_CREATE()
    ON_BN_CLICKED(1004, &CTradingView::OnBtnSubmit) // ID for Submit Button
END_MESSAGE_MAP()

CTradingView::CTradingView()
{
}

CTradingView::~CTradingView()
{
    m_client.Disconnect();
}

BOOL CTradingView::Create(DWORD dwStyle, const RECT& rect, CWnd* pParentWnd, UINT nID) {
    return CWnd::Create(NULL, NULL, dwStyle, rect, pParentWnd, nID, NULL);
}

int CTradingView::OnCreate(LPCREATESTRUCT lpCreateStruct) {
    if (CWnd::OnCreate(lpCreateStruct) == -1) return -1;
    
    // Create UI Controls manually (layout hardcoded for demo)
    m_lblSymbol.Create(_T("Symbol:"), WS_CHILD | WS_VISIBLE, CRect(10, 10, 70, 30), this);
    m_editSymbol.Create(WS_CHILD | WS_VISIBLE | WS_BORDER, CRect(80, 10, 180, 30), this, 1001);
    
    m_lblQty.Create(_T("Qty:"), WS_CHILD | WS_VISIBLE, CRect(200, 10, 240, 30), this);
    m_editQty.Create(WS_CHILD | WS_VISIBLE | WS_BORDER, CRect(250, 10, 350, 30), this, 1002);
    
    m_lblPrice.Create(_T("Price:"), WS_CHILD | WS_VISIBLE, CRect(370, 10, 420, 30), this);
    m_editPrice.Create(WS_CHILD | WS_VISIBLE | WS_BORDER, CRect(430, 10, 530, 30), this, 1003);
    
    m_btnSubmit.Create(_T("Submit Order"), WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, CRect(550, 10, 650, 30), this, 1004);
    
    // Create List Control for Order Book
    m_orderBookGrid.Create(WS_CHILD | WS_VISIBLE | WS_BORDER | LVS_REPORT, CRect(10, 50, 650, 300), this, 1005);
    m_orderBookGrid.InsertColumn(0, _T("Order ID"), LVCFMT_LEFT, 100);
    m_orderBookGrid.InsertColumn(1, _T("Symbol"), LVCFMT_LEFT, 80);
    m_orderBookGrid.InsertColumn(2, _T("Side"), LVCFMT_LEFT, 60);
    m_orderBookGrid.InsertColumn(3, _T("Qty"), LVCFMT_RIGHT, 80);
    m_orderBookGrid.InsertColumn(4, _T("Price"), LVCFMT_RIGHT, 80);
    m_orderBookGrid.InsertColumn(5, _T("Status"), LVCFMT_LEFT, 100);
    
    // Attempt to connect to OMS
    m_client.Connect("127.0.0.1", 8888);
    
    return 0;
}

void CTradingView::OnPaint() 
{
    CPaintDC dc(this);
}

void CTradingView::OnBtnSubmit() {
    CString strSymbol, strQty, strPrice;
    m_editSymbol.GetWindowText(strSymbol);
    m_editQty.GetWindowText(strQty);
    m_editPrice.GetWindowText(strPrice);
    
    // Simple validation
    if (strSymbol.IsEmpty() || strQty.IsEmpty()) {
        MessageBox(_T("Please enter Symbol and Quantity"), _T("Error"), MB_OK);
        return;
    }
    
    // Construct JSON (simplified manually)
    // "{"symbol": "AAPL", "quantity": 100, ...}"
    CString json;
    json.Format(_T("{\"symbol\":\"%s\", \"quantity\":%s, \"price\":%s}"), strSymbol, strQty, strPrice);
    
    // Convert to std::string for socket
    CT2CA pszConvertedAnsiString(json);
    std::string strStd(pszConvertedAnsiString);
    
    if (m_client.SendOrder(strStd)) {
        // Add to grid locally as pending
        int nItem = m_orderBookGrid.InsertItem(0, _T("PENDING")); // Order ID placeholder
        m_orderBookGrid.SetItemText(nItem, 1, strSymbol);
        m_orderBookGrid.SetItemText(nItem, 3, strQty);
        m_orderBookGrid.SetItemText(nItem, 4, strPrice);
        m_orderBookGrid.SetItemText(nItem, 5, _T("SENT"));
    } else {
         MessageBox(_T("Failed to send order. OMS not connected?"), _T("Error"), MB_OK);
    }
}
