#include "MatchingEngine.h"

MatchingEngine::MatchingEngine() {}

OrderBook& MatchingEngine::getOrderBook(const std::string& symbol) {
    if (orderBooks_.find(symbol) == orderBooks_.end()) {
        orderBooks_.emplace(symbol, OrderBook(symbol));
    }
    return orderBooks_.at(symbol);
}

std::vector<Trade> MatchingEngine::processOrder(Order& order) {
    OrderBook& book = getOrderBook(order.symbol);
    return book.addOrder(order);
}
