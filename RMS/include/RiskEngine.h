#pragma once

#include "DataStructs.h"
#include <vector>
#include <string>

class RiskEngine {
public:
    struct RiskLimit {
        int maxOrderQuantity;
        double maxOrderValue;
        double maxPositionValue;
    };

    RiskEngine();

    bool checkRisk(const Order& order, std::string& rejectReason);
    void updatePosition(const std::string& symbol, int quantity, double price);

private:
    RiskLimit limits_;
    // Simplified position tracking: Symbol -> Net Quantity
    std::map<std::string, int> positions_;
};
