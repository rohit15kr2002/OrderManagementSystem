#pragma once

#include "Interfaces.h"
#include <iostream>
#include <queue>
#include <mutex>

class MockMessageQueue : public IMessageQueue {
    std::queue<std::pair<std::string, std::string>> outgoing;
    std::mutex mtx;

public:
    void subscribe(const std::string& topic) override {
        // std::cout << "Subscribed to " << topic << std::endl;
    }

    void send(const std::string& topic, const std::string& message) override {
        std::lock_guard<std::mutex> lock(mtx);
        outgoing.push({topic, message});
        // std::cout << "Sent to " << topic << ": " << message << std::endl;
    }

    void poll(std::function<void(const std::string& topic, const std::string& message)> callback) override {
        // In a real mock, we might inject messages here.
    }
    
    // Test helper
    std::pair<std::string, std::string> popSentMessage() {
        std::lock_guard<std::mutex> lock(mtx);
        if (outgoing.empty()) return {"", ""};
        auto val = outgoing.front();
        outgoing.pop();
        return val;
    }
};

class MockDatabase : public IDatabase {
public:
    void connect(const std::string& connectionString) override {
        std::cout << "Mock DB connected to " << connectionString << std::endl;
    }
    void executeQuery(const std::string& query) override {
        // std::cout << "Executed query: " << query << std::endl;
    }
};
