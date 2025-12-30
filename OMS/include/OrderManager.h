#pragma once

#include "DataStructs.h"
#include <map>
#include <string>
#include <mutex>
#include <functional>

// Forward declaration
#ifdef _WIN32
#include <winsock2.h>
#else
typedef int SOCKET;
#endif

class OrderManager {
public:
    OrderManager();
    
    // Set callback for sending updates back to client
    void setSendCallback(std::function<void(SOCKET, const std::string&)> callback);

    // Register a client socket (e.g. associate with user)
    // For simplicity, we'll just broadcast updates to the socket that originated the order
    void registerClient(const std::string& orderId, SOCKET socket);

    void newOrder(Order& order);
    void updateOrderStatus(const std::string& orderId, OrderStatus status, const std::string& reason = "");
    void processFill(const std::string& orderId, int filledQty, double fillPrice);
    Order getOrder(const std::string& orderId);

private:
    std::map<std::string, Order> orders_;
    std::map<std::string, SOCKET> orderSockets_; // Map OrderID -> Client Socket
    std::mutex mtx_;
    std::function<void(SOCKET, const std::string&)> sendCallback_;
    
    void notifyClient(const Order& order);
};
