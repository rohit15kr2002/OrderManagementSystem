#pragma once

#include <string>
#include <vector>
#include <functional>

// Abstract interface for Message Queue (Kafka)
class IMessageQueue {
public:
    virtual ~IMessageQueue() = default;
    virtual void subscribe(const std::string& topic) = 0;
    virtual void send(const std::string& topic, const std::string& message) = 0;
    virtual void poll(std::function<void(const std::string& topic, const std::string& message)> callback) = 0;
};

// Abstract interface for Database
class IDatabase {
public:
    virtual ~IDatabase() = default;
    virtual void connect(const std::string& connectionString) = 0;
    virtual void executeQuery(const std::string& query) = 0;
};
