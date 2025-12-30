#include "IOCPNetwork.h"
#include <iostream>
#include <vector>
#include <algorithm>

#ifdef _WIN32

// Per-I/O context data
struct IO_CONTEXT {
    OVERLAPPED overlapped;
    WSABUF wsaBuf;
    char buffer[4096]; // Larger buffer
    int operation; // 0 for Read, 1 for Write
    SOCKET socket;
    std::vector<char> pendingData; // Store partial messages
};

IOCPNetwork::IOCPNetwork(int port, std::function<void(char*, int, SOCKET)> onDataReceived) 
    : port_(port), running_(false), onDataReceived_(onDataReceived) {
    
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);
    completionPort_ = CreateIoCompletionPort(INVALID_HANDLE_VALUE, NULL, 0, 0);
}

IOCPNetwork::~IOCPNetwork() {
    Stop();
    WSACleanup();
}

void IOCPNetwork::Start() {
    running_ = true;
    
    listenSocket_ = WSASocket(AF_INET, SOCK_STREAM, IPPROTO_TCP, NULL, 0, WSA_FLAG_OVERLAPPED);
    
    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(port_);

    bind(listenSocket_, (SOCKADDR*)&serverAddr, sizeof(serverAddr));
    listen(listenSocket_, SOMAXCONN);

    std::cout << "[IOCP] Server listening on port " << port_ << std::endl;

    for (int i = 0; i < 4; ++i) {
        threads_.emplace_back(&IOCPNetwork::WorkerThread, this);
    }
    
    while (running_) {
        SOCKET clientSocket = accept(listenSocket_, NULL, NULL);
        if (clientSocket != INVALID_SOCKET) {
             CreateIoCompletionPort((HANDLE)clientSocket, completionPort_, (ULONG_PTR)clientSocket, 0);
             
             // Post initial Read
             IO_CONTEXT* ioContext = new IO_CONTEXT;
             ZeroMemory(&ioContext->overlapped, sizeof(OVERLAPPED));
             ioContext->socket = clientSocket;
             ioContext->wsaBuf.len = 4096;
             ioContext->wsaBuf.buf = ioContext->buffer;
             ioContext->operation = 0; // Read
             
             DWORD flags = 0;
             if (WSARecv(clientSocket, &ioContext->wsaBuf, 1, NULL, &flags, &ioContext->overlapped, NULL) == SOCKET_ERROR) {
                 if (WSAGetLastError() != WSA_IO_PENDING) {
                     closesocket(clientSocket);
                     delete ioContext;
                 }
             }
        }
    }
}

void IOCPNetwork::Send(SOCKET clientSocket, const std::string& message) {
    // In a real IOCP system, we should use WSASend with Overlapped I/O
    // For simplicity in this demo (and to avoid complex buffer management for writes), 
    // we will just use blocking send or a simple overlapped send without tracking.
    // Ideally: Allocate a Write IO_CONTEXT, copy buffer, WSASend.
    
    IO_CONTEXT* ioContext = new IO_CONTEXT;
    ZeroMemory(&ioContext->overlapped, sizeof(OVERLAPPED));
    ioContext->socket = clientSocket;
    ioContext->operation = 1; // Write
    
    // Copy data to buffer (handling overflow needed in prod)
    size_t copyLen = std::min(message.length(), (size_t)4096);
    memcpy(ioContext->buffer, message.c_str(), copyLen);
    ioContext->wsaBuf.len = (ULONG)copyLen;
    ioContext->wsaBuf.buf = ioContext->buffer;
    
    if (WSASend(clientSocket, &ioContext->wsaBuf, 1, NULL, 0, &ioContext->overlapped, NULL) == SOCKET_ERROR) {
        if (WSAGetLastError() != WSA_IO_PENDING) {
            // Write failed
            delete ioContext;
        }
    }
}

void IOCPNetwork::Stop() {
    running_ = false;
    closesocket(listenSocket_);
    CloseHandle(completionPort_);
    for (auto& t : threads_) {
        if (t.joinable()) t.join();
    }
}

void IOCPNetwork::WorkerThread() {
    DWORD bytesTransferred;
    ULONG_PTR completionKey;
    LPOVERLAPPED overlapped;

    while (running_) {
        BOOL result = GetQueuedCompletionStatus(completionPort_, &bytesTransferred, &completionKey, &overlapped, 100);
        
        if (overlapped) {
            IO_CONTEXT* ioContext = (IO_CONTEXT*)overlapped;
            
            if (!result || (bytesTransferred == 0 && ioContext->operation == 0)) {
                closesocket(ioContext->socket);
                delete ioContext;
                continue;
            }

            if (ioContext->operation == 0) { // Read completed
                ioContext->pendingData.insert(ioContext->pendingData.end(), ioContext->buffer, ioContext->buffer + bytesTransferred);
                
                auto it = ioContext->pendingData.begin();
                while (true) {
                    auto newline = std::find(it, ioContext->pendingData.end(), '\n');
                    if (newline == ioContext->pendingData.end()) break;
                    
                    int msgLen = std::distance(it, newline);
                    if (msgLen > 0) {
                        std::string msg(it, newline);
                         // Pass socket to callback so we know who sent it
                         onDataReceived_((char*)msg.c_str(), msg.length(), ioContext->socket);
                    }
                    it = newline + 1;
                }
                ioContext->pendingData.erase(ioContext->pendingData.begin(), it);
                
                ZeroMemory(&ioContext->overlapped, sizeof(OVERLAPPED));
                ioContext->wsaBuf.len = 4096;
                ioContext->wsaBuf.buf = ioContext->buffer;
                DWORD flags = 0;
                if (WSARecv(ioContext->socket, &ioContext->wsaBuf, 1, NULL, &flags, &ioContext->overlapped, NULL) == SOCKET_ERROR) {
                    if (WSAGetLastError() != WSA_IO_PENDING) {
                        closesocket(ioContext->socket);
                        delete ioContext;
                    }
                }
            } else if (ioContext->operation == 1) { // Write completed
                // Clean up write context
                delete ioContext;
            }
        }
    }
}

#endif
