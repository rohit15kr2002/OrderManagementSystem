#pragma once

#ifdef _WIN32
#include <winsock2.h>
#include <windows.h>
#include <mswsock.h>
#include <vector>
#include <thread>
#include <functional>
#include <mutex>

#pragma comment(lib, "ws2_32.lib")

// Simple IOCP Server Structure
class IOCPNetwork {
public:
    IOCPNetwork(int port, std::function<void(char*, int, SOCKET)> onDataReceived);
    ~IOCPNetwork();

    void Start();
    void Stop();
    
    // Thread-safe send
    void Send(SOCKET clientSocket, const std::string& message);

private:
    void WorkerThread();

    HANDLE completionPort_;
    SOCKET listenSocket_;
    int port_;
    bool running_;
    std::vector<std::thread> threads_;
    std::function<void(char*, int, SOCKET)> onDataReceived_;
};

#endif // _WIN32
