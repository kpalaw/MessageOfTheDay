#include "MessageStore.hpp"

#include <cstdio>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <iostream>
#include <mutex>
#include <shared_mutex>

MessageStore::MessageStore(std::string file_path)
    : file_path_(std::move(file_path)) {
    load_from_disk();
}

std::string MessageStore::read() const {
    std::shared_lock<std::shared_mutex> lock(mutex_);
    return message_;
}

void MessageStore::write(const std::string& message) {
    std::unique_lock<std::shared_mutex> lock(mutex_);
    save_to_disk(message);
    message_ = message;
}

void MessageStore::load_from_disk() {
    std::unique_lock<std::shared_mutex> lock(mutex_);

    std::ifstream in(file_path_, std::ios::binary);
    if (!in) {
        message_ = "Welcome. No message has been set yet.";
        save_to_disk(message_);
        return;
    }

    std::ostringstream ss;
    ss << in.rdbuf();
    message_ = ss.str();
}

void MessageStore::save_to_disk(const std::string& message) {
    const std::string temp_path = file_path_ + ".tmp";

    {
        std::ofstream out(temp_path, std::ios::binary | std::ios::trunc);
        if (!out) {
            throw std::runtime_error("Failed to open temporary message file for writing");
        }

        out.write(message.data(), static_cast<std::streamsize>(message.size()));
        out.flush();

        if (!out) {
            throw std::runtime_error("Failed to write message to temporary file");
        }
    }

    if (std::rename(temp_path.c_str(), file_path_.c_str()) != 0) {
        throw std::runtime_error("Failed to replace message file");
    }
}

void MessageStore::wait_until_idle() const {
    std::shared_lock<std::shared_mutex> lock(mutex_);
}