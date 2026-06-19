#pragma once

#include <mutex>
#include <string>

class Logger {
public:
    explicit Logger(std::string file_path);

    void log_read(const std::string& client_ip);
    void log_write(const std::string& client_ip, std::size_t new_size, const std::string& preview);
    void log_shutdown(const std::string& client_ip);
    void log_error(const std::string& client_ip, const std::string& error);

private:
    void write_line(const std::string& line);
    static std::string current_timestamp();
    static std::string sanitise_for_log(const std::string& text);

    std::string file_path_;
    std::mutex mutex_;
};
