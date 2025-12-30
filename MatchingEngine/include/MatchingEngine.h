#pragma once

#include "OrderBook.h"
#include <map>
#include <string>
#include <vector>

class MatchingEngine {
public:
    MatchingEngine();
    
    // Process an order (match or add to book)
    std::vector<Trade> processOrder(Order& order);

    // Get order book for symbol (creates if not exists)
    OrderBook& getOrderBook(const std::string& symbol);

private:
    std::map<std::string, OrderBook> orderBooks_;
};
