#include "OrderManager.h"
#include <iostream>
#include <sstream>

OrderManager::OrderManager() {}

void OrderManager::setSendCallback(std::function<void(SOCKET, const std::string&)> callback) {
    sendCallback_ = callback;
}

void OrderManager::registerClient(const std::string& orderId, SOCKET socket) {
    std::lock_guard<std::mutex> lock(mtx_);
    orderSockets_[orderId] = socket;
}

void OrderManager::newOrder(Order& order) {
    std::lock_guard<std::mutex> lock(mtx_);
    order.status = OrderStatus::PENDING_RISK;
    orders_[order.orderId] = order;
    
    std::cout << "[OMS] Order " << order.orderId << " created, status: PENDING_RISK" << std::endl;
    notifyClient(order);
}

void OrderManager::updateOrderStatus(const std::string& orderId, OrderStatus status, const std::string& reason) {
    std::lock_guard<std::mutex> lock(mtx_);
    if (orders_.find(orderId) != orders_.end()) {
        Order& order = orders_[orderId];
        order.status = status;
        
        std::cout << "[OMS] Order " << orderId << " updated to status: " << static_cast<int>(status) << std::endl;
        
        notifyClient(order); // Notify frontend
        
        if (status == OrderStatus::RISK_APPROVED) {
            std::cout << "[OMS] Forwarding " << orderId << " to Gateway." << std::endl;
        }
    }
}

void OrderManager::processFill(const std::string& orderId, int filledQty, double fillPrice) {
    std::lock_guard<std::mutex> lock(mtx_);
    if (orders_.find(orderId) != orders_.end()) {
        Order& order = orders_[orderId];
        order.filledQuantity += filledQty;
        
        if (order.filledQuantity >= order.quantity) {
            order.status = OrderStatus::FILLED;
        } else {
            order.status = OrderStatus::PARTIALLY_FILLED;
        }
        std::cout << "[OMS] Fill received for " << orderId << ": " << filledQty << "@" << fillPrice << std::endl;
        notifyClient(order);
    }
}

Order OrderManager::getOrder(const std::string& orderId) {
    std::lock_guard<std::mutex> lock(mtx_);
    if (orders_.find(orderId) != orders_.end()) {
        return orders_[orderId];
    }
    return Order();
}

void OrderManager::notifyClient(const Order& order) {
    if (sendCallback_ && orderSockets_.count(order.orderId)) {
        SOCKET client = orderSockets_[order.orderId];
        // Create simple JSON update
        std::stringstream ss;
        ss << "{\"type\":\"update\",\"orderId\":\"" << order.orderId 
           << "\",\"status\":" << static_cast<int>(order.status) 
           << ",\"filled\":" << order.filledQuantity << "}\n";
        
        // We call this holding the lock, but Send is thread-safe (just appends to IO)
        // Ideally, we shouldn't hold lock during IO, but IOCP Send is fast (async post)
        sendCallback_(client, ss.str());
    }
}
