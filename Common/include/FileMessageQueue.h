#pragma once

#include "Interfaces.h"
#include <string>
#include <fstream>
#include <iostream>
#include <thread>
#include <vector>
#include <filesystem>
#include <mutex>

class FileMessageQueue : public IMessageQueue {
public:
    FileMessageQueue(const std::string& filename = "simulated_kafka.log") 
        : filename_(filename), running_(true) {
        
        // Open file in append mode to ensure it exists
        std::ofstream outfile(filename_, std::ios::app);
        outfile.close();
        
        // Start at the end of the file to only read new messages
        // OR start at beginning? For a simulation, beginning is fine, or end.
        // Let's start at end to avoid re-processing old runs.
        std::ifstream infile(filename_, std::ios::ate);
        lastPos_ = infile.tellg();
    }

    ~FileMessageQueue() {
        running_ = false;
    }

    void subscribe(const std::string& topic) override {
        std::lock_guard<std::mutex> lock(mtx_);
        subscribedTopics_.push_back(topic);
    }

    void send(const std::string& topic, const std::string& message) override {
        std::lock_guard<std::mutex> lock(fileMtx_);
        std::ofstream outfile(filename_, std::ios::app);
        outfile << topic << "|" << message << std::endl;
    }

    void poll(std::function<void(const std::string& topic, const std::string& message)> callback) override {
        // Simple polling implementation
        // In a real loop, this would be called repeatedly
        
        std::ifstream infile(filename_);
        if (!infile.is_open()) return;

        infile.seekg(lastPos_);
        
        std::string line;
        while (std::getline(infile, line)) {
            // Parse TOPIC|MESSAGE
            size_t delimiter = line.find('|');
            if (delimiter != std::string::npos) {
                std::string topic = line.substr(0, delimiter);
                std::string msg = line.substr(delimiter + 1);

                // Check subscription
                bool relevant = false;
                {
                    std::lock_guard<std::mutex> lock(mtx_);
                    for (const auto& sub : subscribedTopics_) {
                        if (sub == topic) {
                            relevant = true;
                            break;
                        }
                    }
                }

                if (relevant) {
                    callback(topic, msg);
                }
            }
        }
        
        // Update position
        infile.clear(); // Clear eof bit
        lastPos_ = infile.tellg();
    }

private:
    std::string filename_;
    std::streampos lastPos_;
    std::vector<std::string> subscribedTopics_;
    std::mutex mtx_; // For subscriptions
    static std::mutex fileMtx_; // For file writing (process-local, but file locking needed for inter-process)
    bool running_;
};
