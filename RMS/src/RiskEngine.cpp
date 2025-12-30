#include "RiskEngine.h"
#include <cmath>

RiskEngine::RiskEngine() {
    // Default limits
    limits_.maxOrderQuantity = 10000;
    limits_.maxOrderValue = 1000000.0;
    limits_.maxPositionValue = 5000000.0;
}

bool RiskEngine::checkRisk(const Order& order, std::string& rejectReason) {
    // 1. Max Order Quantity
    if (order.quantity > limits_.maxOrderQuantity) {
        rejectReason = "Order quantity exceeds limit (" + std::to_string(limits_.maxOrderQuantity) + ")";
        return false;
    }

    // 2. Max Order Value
    double orderValue = order.quantity * order.price;
    if (orderValue > limits_.maxOrderValue) {
        rejectReason = "Order value exceeds limit";
        return false;
    }

    // 3. Position Limit (Simulated)
    // In real system, we'd check against current position + new order
    // Here we just accept for simplicity unless it's a huge new position
    
    return true;
}

void RiskEngine::updatePosition(const std::string& symbol, int quantity, double price) {
    positions_[symbol] += quantity;
}
