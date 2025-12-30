#include <iostream>
#include <thread>
#include <chrono>
#include "MatchingEngine.h"
#include "FileMessageQueue.h"
#include "Message.h"

// Parse JSON helper (Simulated)
Order parseOrder(const std::string& json) {
    Order o;
    // Extract ID, Side, Price, Qty manually or use regex
    // For this demo, we assume the OrderGenerator produces a specific format or we rely on basic parsing
    // Re-using the logic from OMS/main.cpp would be cleaner in Common, but copying for speed here
    
    // Fallback: Create dummy order if parsing fails
    o.symbol = "AAPL";
    o.quantity = 100;
    o.price = 150.0;
    o.side = Side::BUY; 
    
    // Naive parse Side
    if (json.find("SELL") != std::string::npos) o.side = Side::SELL;
    
    // Naive parse Price
     size_t pricePos = json.find("\"price\":");
    if (pricePos != std::string::npos) {
        size_t comma = json.find(",", pricePos);
        size_t endBrace = json.find("}", pricePos);
        size_t end = (comma != std::string::npos && comma < endBrace) ? comma : endBrace;
        try { o.price = std::stod(json.substr(pricePos + 9, end - (pricePos + 9))); } catch(...) {}
    }
    
     // Naive parse Qty
     size_t qtyPos = json.find("\"quantity\":");
    if (qtyPos != std::string::npos) {
        size_t comma = json.find(",", qtyPos);
        size_t endBrace = json.find("}", qtyPos);
        size_t end = (comma != std::string::npos && comma < endBrace) ? comma : endBrace;
        try { o.quantity = std::stoi(json.substr(qtyPos + 11, end - (qtyPos + 11))); } catch(...) {}
    }

    // Parse OrderID
    size_t idPos = json.find("\"orderId\":\"");
    if (idPos != std::string::npos) {
        size_t endQuote = json.find("\"", idPos + 11);
        o.orderId = json.substr(idPos + 11, endQuote - (idPos + 11));
    }

    return o;
}

int main() {
    std::cout << "Starting Matching Engine..." << std::endl;
    
    MatchingEngine engine;
    FileMessageQueue kafka;
    
    kafka.subscribe("gateway.orders.toEngine");
    
    std::cout << "Matching Engine listening..." << std::endl;

    while (true) {
        kafka.poll([&](const std::string& topic, const std::string& msg){
            std::cout << "[Engine] Processing Order: " << msg << std::endl;
            Order o = parseOrder(msg);
            
            std::vector<Trade> trades = engine.processOrder(o);
            
            for (const auto& t : trades) {
                // Create Fill Message
                FillMessage fill;
                fill.tradeId = t.tradeId;
                fill.orderId = t.orderId;
                fill.symbol = t.symbol;
                fill.filledQuantity = t.quantity;
                fill.fillPrice = t.price;
                
                std::cout << "[Engine] Match! " << t.quantity << "@" << t.price << std::endl;
                kafka.send("engine.fills", fill.toJson());
                
                // Also send fill for counterparty (simplified: assuming we know who it is)
                FillMessage fill2 = fill;
                fill2.orderId = t.counterpartyOrderId;
                kafka.send("engine.fills", fill2.toJson());
            }
        });
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    return 0;
}
