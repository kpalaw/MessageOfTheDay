#pragma once

#include <mutex>
#include <shared_mutex>
#include <string>

class MessageStore {
public:
    explicit MessageStore(std::string file_path);

    std::string read() const;
    void write(const std::string& message);
    void wait_until_idle() const;

private:
    void load_from_disk();
    void save_to_disk(const std::string& message);

    std::string file_path_;
    std::string message_;
    mutable std::shared_mutex mutex_;
};
