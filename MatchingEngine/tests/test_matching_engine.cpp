#include <iostream>
#include <cassert>
#include <vector>
#include "MatchingEngine.h"
#include "DataStructs.h"

void test_simple_match() {
    MatchingEngine engine;
    
    // 1. Add a SELL order (Maker)
    Order sellOrder;
    sellOrder.orderId = "ORD-1";
    sellOrder.symbol = "AAPL";
    sellOrder.side = Side::SELL;
    sellOrder.orderType = OrderType::LIMIT;
    sellOrder.quantity = 100;
    sellOrder.price = 150.0;
    sellOrder.status = OrderStatus::NEW;
    
    std::vector<Trade> trades1 = engine.processOrder(sellOrder);
    assert(trades1.empty()); // Should be added to book
    assert(sellOrder.filledQuantity == 0);
    
    // 2. Add a BUY order (Taker) that matches
    Order buyOrder;
    buyOrder.orderId = "ORD-2";
    buyOrder.symbol = "AAPL";
    buyOrder.side = Side::BUY;
    buyOrder.orderType = OrderType::LIMIT;
    buyOrder.quantity = 50;
    buyOrder.price = 150.0; // Matches
    buyOrder.status = OrderStatus::NEW;

    std::vector<Trade> trades2 = engine.processOrder(buyOrder);
    
    assert(trades2.size() == 1);
    assert(trades2[0].quantity == 50);
    assert(trades2[0].price == 150.0);
    assert(trades2[0].orderId == "ORD-2");
    assert(trades2[0].counterpartyOrderId == "ORD-1");
    
    assert(buyOrder.filledQuantity == 50);
    assert(buyOrder.status == OrderStatus::FILLED);
    
    std::cout << "test_simple_match passed!" << std::endl;
}

void test_price_time_priority() {
    MatchingEngine engine;
    
    // Sell 1: 100 @ 150.0 (Time 1)
    Order s1; s1.orderId = "S1"; s1.symbol = "AAPL"; s1.side = Side::SELL; s1.quantity = 100; s1.price = 150.0; s1.orderType = OrderType::LIMIT;
    engine.processOrder(s1);
    
    // Sell 2: 100 @ 149.0 (Better price)
    Order s2; s2.orderId = "S2"; s2.symbol = "AAPL"; s2.side = Side::SELL; s2.quantity = 100; s2.price = 149.0; s2.orderType = OrderType::LIMIT;
    engine.processOrder(s2);
    
    // Sell 3: 100 @ 150.0 (Time 2)
    Order s3; s3.orderId = "S3"; s3.symbol = "AAPL"; s3.side = Side::SELL; s3.quantity = 100; s3.price = 150.0; s3.orderType = OrderType::LIMIT;
    engine.processOrder(s3);
    
    // Buy 1: 150 @ 151.0 (Matches S2 first, then S1)
    Order b1; b1.orderId = "B1"; b1.symbol = "AAPL"; b1.side = Side::BUY; b1.quantity = 150; b1.price = 151.0; b1.orderType = OrderType::LIMIT;
    std::vector<Trade> trades = engine.processOrder(b1);
    
    assert(trades.size() == 2);
    // First trade should be with S2 (Better Price)
    assert(trades[0].counterpartyOrderId == "S2");
    assert(trades[0].quantity == 100);
    assert(trades[0].price == 149.0);
    
    // Second trade should be with S1 (Time Priority over S3)
    assert(trades[1].counterpartyOrderId == "S1");
    assert(trades[1].quantity == 50);
    assert(trades[1].price == 150.0);
    
    std::cout << "test_price_time_priority passed!" << std::endl;
}

int main() {
    test_simple_match();
    test_price_time_priority();
    return 0;
}
