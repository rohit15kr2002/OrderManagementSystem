#include <iostream>
#include <vector>
#include <random>
#include <thread>
#include "DataStructs.h"
#include "FileMessageQueue.h"
#include "Message.h"

int main() {
    std::cout << "Starting Order Generator..." << std::endl;
    std::cout << "Generating orders to 'oms.orders.new' directly (Backend Load Test Mode)..." << std::endl;
    
    FileMessageQueue kafka;
    int numOrders = 100;
    
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> qtyDist(10, 100); // Small qty to avoid filling immediately?
    std::uniform_real_distribution<> priceDist(149.0, 151.0); // Tight spread for matching
    
    // 1. Submit Sells
    for(int i=0; i<10; ++i) {
        Order o;
        o.orderId = "ORD-SELL-" + std::to_string(i);
        o.userId = "USER1";
        o.symbol = "AAPL";
        o.side = Side::SELL;
        o.orderType = OrderType::LIMIT;
        o.quantity = qtyDist(gen);
        o.price = priceDist(gen);
        o.timestamp = std::time(nullptr);
        
        OrderMessage msg = OrderMessage::fromOrder(o);
        kafka.send("oms.orders.new", msg.toJson());
        std::cout << "Sent Sell: " << o.price << std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
    }
    
    // 2. Submit Buys (should match)
    for(int i=0; i<10; ++i) {
        Order o;
        o.orderId = "ORD-BUY-" + std::to_string(i);
        o.userId = "USER2";
        o.symbol = "AAPL";
        o.side = Side::BUY;
        o.orderType = OrderType::LIMIT;
        o.quantity = qtyDist(gen);
        o.price = 152.0; // Aggressive buy
        o.timestamp = std::time(nullptr);
        
        OrderMessage msg = OrderMessage::fromOrder(o);
        kafka.send("oms.orders.new", msg.toJson());
        std::cout << "Sent Buy: " << o.price << std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
    }
    
    std::cout << "Finished generating orders." << std::endl;
    return 0;
}
