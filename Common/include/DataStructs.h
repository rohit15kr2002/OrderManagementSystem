#pragma once

#include <string>
#include <chrono>

enum class OrderType {
    MARKET,
    LIMIT,
    STOP
};

enum class Side {
    BUY,
    SELL
};

enum class TimeInForce {
    DAY,
    GTC,
    IOC,
    FOK
};

enum class OrderStatus {
    NEW,
    PENDING_RISK,
    RISK_APPROVED,
    SENT_TO_MARKET,
    ACKNOWLEDGED,
    PARTIALLY_FILLED,
    FILLED,
    CANCELLED,
    REJECTED,
    EXPIRED
};

struct Order {
    std::string orderId;
    std::string userId;
    std::string symbol;
    Side side;
    OrderType orderType;
    int quantity;
    double price;
    TimeInForce timeInForce;
    OrderStatus status;
    int filledQuantity;
    long long timestamp; // Epoch milliseconds

    Order() : quantity(0), price(0.0), filledQuantity(0), status(OrderStatus::NEW), timestamp(0) {}
};

struct Trade {
    std::string tradeId;
    std::string orderId;
    std::string symbol;
    Side side;
    int quantity;
    double price;
    long long timestamp;
    std::string counterpartyOrderId; 
};
