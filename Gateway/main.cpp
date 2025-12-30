#include <iostream>
#include <thread>
#include "FileMessageQueue.h"

int main() {
    std::cout << "Starting Order Gateway..." << std::endl;
    
    FileMessageQueue kafka;
    kafka.subscribe("rms.orders.approved");
    kafka.subscribe("engine.fills");
    
    std::cout << "Gateway listening..." << std::endl;
    
    while(true) {
        kafka.poll([&](const std::string& topic, const std::string& msg){
            if (topic == "rms.orders.approved") {
                std::cout << "[Gateway] Routing order to Engine: " << msg << std::endl;
                kafka.send("gateway.orders.toEngine", msg);
            } else if (topic == "engine.fills") {
                std::cout << "[Gateway] Received Fill from Engine: " << msg << std::endl;
                kafka.send("gateway.fills", msg);
            }
        });
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    return 0;
}
