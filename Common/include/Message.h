#pragma once

#include "DataStructs.h"
#include <string>
#include <sstream>

// Very simple JSON-like structure for demo purposes
// In production, use nlohmann/json

struct OrderMessage {
    std::string orderId;
    std::string userId;
    std::string symbol;
    std::string side;
    std::string orderType;
    int quantity;
    double price;
    std::string timeInForce;
    long long timestamp;

    static OrderMessage fromOrder(const Order& order) {
        OrderMessage msg;
        msg.orderId = order.orderId;
        msg.userId = order.userId;
        msg.symbol = order.symbol;
        msg.side = (order.side == Side::BUY) ? "BUY" : "SELL";
        msg.orderType = (order.orderType == OrderType::LIMIT) ? "LIMIT" : "MARKET"; // Simplify
        msg.quantity = order.quantity;
        msg.price = order.price;
        msg.timeInForce = "DAY"; // Simplify
        msg.timestamp = order.timestamp;
        return msg;
    }

    // A real implementation would use a JSON library to serialize
    std::string toJson() const {
        std::stringstream ss;
        ss << "{\"orderId\":\"" << orderId << "\",";
        ss << "\"userId\":\"" << userId << "\",";
        ss << "\"symbol\":\"" << symbol << "\",";
        ss << "\"side\":\"" << side << "\",";
        ss << "\"quantity\":" << quantity << ",";
        ss << "\"price\":" << price << "}";
        return ss.str();
    }
};

struct FillMessage {
    std::string tradeId;
    std::string orderId;
    std::string symbol;
    std::string side;
    int filledQuantity;
    double fillPrice;
    long long timestamp;
    
     std::string toJson() const {
        std::stringstream ss;
        ss << "{\"tradeId\":\"" << tradeId << "\",";
        ss << "\"orderId\":\"" << orderId << "\",";
        ss << "\"symbol\":\"" << symbol << "\",";
        ss << "\"filledQuantity\":" << filledQuantity << ",";
        ss << "\"fillPrice\":" << fillPrice << "}";
        return ss.str();
    }
};
