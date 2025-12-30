#include <iostream>
#include <thread>
#include "RiskEngine.h"
#include "FileMessageQueue.h"

int main() {
    std::cout << "Starting Risk Management System..." << std::endl;
    RiskEngine riskEngine;
    FileMessageQueue kafka;
    
    kafka.subscribe("oms.orders.new");
    
    std::cout << "RMS listening on 'oms.orders.new'..." << std::endl;

    while (true) {
        kafka.poll([&](const std::string& topic, const std::string& msg){
            std::cout << "[RMS] Processing: " << msg << std::endl;
            // Parse JSON (Simulated) - Just assume it's valid and grab OrderID
            // In real code: nlohmann::json::parse(msg)
            
            // Auto-Approve for simulation
            // Construct approval message
            // "{"orderId": "...", "status": "APPROVED"}"
            // We reuse the message for simplicity, assuming it contains orderId
            
            std::this_thread::sleep_for(std::chrono::milliseconds(50)); // Sim processing time
            kafka.send("rms.orders.approved", msg);
            std::cout << "[RMS] Approved order." << std::endl;
        });
        
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    return 0;
}
