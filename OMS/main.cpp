#include <iostream>
#include <thread>
#include "OrderManager.h"
#include "DataStructs.h"
#include "FileMessageQueue.h" // Use File Queue for Sim
#include "Message.h"

// Conditional include
#ifdef _WIN32
#include "IOCPNetwork.h"
#include <string>
#include <sstream>

Order parseOrder(const std::string& json) {
    Order o;
    o.orderId = "ORD-" + std::to_string(std::time(nullptr));
    o.status = OrderStatus::NEW;
    o.symbol = "UNKNOWN";
    
    // Very naive parsing
    size_t symPos = json.find("\"symbol\":\"");
    if (symPos != std::string::npos) {
        size_t endQuote = json.find("\"", symPos + 10);
        o.symbol = json.substr(symPos + 10, endQuote - (symPos + 10));
    }
    
    size_t qtyPos = json.find("\"quantity\":");
    if (qtyPos != std::string::npos) {
        size_t comma = json.find(",", qtyPos);
        size_t endBrace = json.find("}", qtyPos);
        size_t end = (comma != std::string::npos && comma < endBrace) ? comma : endBrace;
        std::string qtyStr = json.substr(qtyPos + 11, end - (qtyPos + 11));
        try { o.quantity = std::stoi(qtyStr); } catch (...) { o.quantity = 0; }
    }
    
    size_t pricePos = json.find("\"price\":");
    if (pricePos != std::string::npos) {
        size_t comma = json.find(",", pricePos);
        size_t endBrace = json.find("}", pricePos);
        size_t end = (comma != std::string::npos && comma < endBrace) ? comma : endBrace;
        std::string priceStr = json.substr(pricePos + 9, end - (pricePos + 9));
         try { o.price = std::stod(priceStr); } catch (...) { o.price = 0.0; }
    }
    
    // Extract ID if present (for OrderGenerator flow)
    size_t idPos = json.find("\"orderId\":\"");
    if (idPos != std::string::npos) {
        size_t endQuote = json.find("\"", idPos + 11);
        o.orderId = json.substr(idPos + 11, endQuote - (idPos + 11));
    }

    o.side = Side::BUY; 
    o.orderType = OrderType::LIMIT;
    return o;
}
#endif

int main() {
    std::cout << "Starting Order Management System..." << std::endl;
    
    OrderManager orderManager;
    FileMessageQueue kafka;

    kafka.subscribe("rms.orders.approved");
    kafka.subscribe("rms.orders.rejected");
    kafka.subscribe("gateway.fills");
    // Also subscribe to 'oms.orders.new' if we want to "spy" on Generator for simulation map population
    // In a real system, OMS creates the order. Here, Generator bypasses OMS for backend load test.
    // To make the map work for Generator orders, let's subscribe to spy.
    kafka.subscribe("oms.orders.new"); 

#ifdef _WIN32
    IOCPNetwork network(8888, [&](char* data, int len, SOCKET clientSocket) {
        std::string msg(data, len);
        std::cout << "[OMS] Received from Client: " << msg << std::endl;
        
        try {
            Order o = parseOrder(msg);
            std::cout << "[OMS] Parsed Order: " << o.symbol << " " << o.quantity << " @ " << o.price << std::endl;
            
            orderManager.registerClient(o.orderId, clientSocket);
            orderManager.newOrder(o);
            
            // Send to RMS
            OrderMessage om = OrderMessage::fromOrder(o);
            kafka.send("oms.orders.new", om.toJson());
            
        } catch (const std::exception& e) {
            std::cerr << "Error parsing order: " << e.what() << std::endl;
        }
    });
    
    orderManager.setSendCallback([&](SOCKET s, const std::string& m) {
        network.Send(s, m);
    });
    
    std::thread networkThread([&](){ network.Start(); });
    
    // Polling thread for Kafka
    std::thread kafkaThread([&](){
        while(true) {
            kafka.poll([&](const std::string& topic, const std::string& msg){
                // std::cout << "[OMS] Kafka Msg on " << topic << ": " << msg << std::endl;
                
                // Helper to extract OrderID quickly
                std::string orderId;
                size_t idPos = msg.find("\"orderId\":\"");
                if (idPos != std::string::npos) {
                    size_t endQuote = msg.find("\"", idPos + 11);
                    orderId = msg.substr(idPos + 11, endQuote - (idPos + 11));
                }

                if (topic == "oms.orders.new") {
                    // "Spying" on orders from Generator to populate our map
                    // Otherwise updateOrderStatus will fail (Order not found)
                     try {
                        Order o = parseOrder(msg); // Reuse parser
                        if (orderManager.getOrder(o.orderId).orderId.empty()) {
                             orderManager.newOrder(o); // Add to map
                             std::cout << "[OMS] Tracked external order: " << o.orderId << std::endl;
                        }
                    } catch(...) {}
                }
                else if (topic == "rms.orders.approved") {
                    orderManager.updateOrderStatus(orderId, OrderStatus::RISK_APPROVED);
                }
                else if (topic == "rms.orders.rejected") {
                    orderManager.updateOrderStatus(orderId, OrderStatus::REJECTED);
                }
                else if (topic == "gateway.fills") {
                     // Parse fill details
                     int filledQty = 0;
                     double fillPrice = 0.0;
                     
                     size_t qtyPos = msg.find("\"filledQuantity\":");
                     if (qtyPos != std::string::npos) {
                         // Simplify parsing
                         try { filledQty = std::stoi(msg.substr(qtyPos + 17)); } catch(...) {}
                     }
                     size_t pricePos = msg.find("\"fillPrice\":");
                     if (pricePos != std::string::npos) {
                         try { fillPrice = std::stod(msg.substr(pricePos + 12)); } catch(...) {}
                     }
                     
                     orderManager.processFill(orderId, filledQty, fillPrice);
                }
            });
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
    });

    networkThread.join();
    kafkaThread.join();
#else
    std::cout << "Running in Non-Windows mode (Mocking Network)" << std::endl;
     std::thread kafkaThread([&](){
        while(true) {
             kafka.poll([](const std::string& topic, const std::string& msg){
                 std::cout << "Got: " << msg << std::endl;
             });
             std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
     });
     kafkaThread.join();
#endif

    return 0;
}
