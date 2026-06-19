#include "Logger.hpp"

#include <chrono>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <sstream>

Logger::Logger(std::string file_path)
    : file_path_(std::move(file_path)) {}

void Logger::log_read(const std::string& client_ip) {
    write_line(current_timestamp() + " ip=" + client_ip + " access=READ");
}

void Logger::log_write(const std::string& client_ip, std::size_t new_size, const std::string& preview) {
    write_line(current_timestamp() + " ip=" + client_ip +
               " access=MODIFY new_size=" + std::to_string(new_size) +
               " preview=\"" + sanitise_for_log(preview) + "\"");
}

void Logger::log_shutdown(const std::string& client_ip) {
    write_line(current_timestamp() + " ip=" + client_ip + " access=SHUTDOWN");
}

void Logger::log_error(const std::string& client_ip, const std::string& error) {
    write_line(current_timestamp() + " ip=" + client_ip +
               " access=ERROR detail=\"" + sanitise_for_log(error) + "\"");
}

void Logger::write_line(const std::string& line) {
    std::lock_guard<std::mutex> lock(mutex_);

    std::ofstream out(file_path_, std::ios::app);
    out << line << '\n';
}

std::string Logger::current_timestamp() {
    const auto now = std::chrono::system_clock::now();
    const auto now_time = std::chrono::system_clock::to_time_t(now);

    std::tm tm_snapshot{};
    gmtime_r(&now_time, &tm_snapshot);
    
    std::ostringstream ss;
    ss << std::put_time(&tm_snapshot, "%Y-%m-%dT%H:%M:%SZ");
    return ss.str();
}

std::string Logger::sanitise_for_log(const std::string& text) {
    std::string result;
    result.reserve(text.size());

    for (char c : text) {
        if (c == '\n' || c == '\r' || c == '\t') {
            result.push_back(' ');
        } else {
            result.push_back(c);
        }
    }

    constexpr std::size_t max_preview = 80;
    if (result.size() > max_preview) {
        result.resize(max_preview);
        result += "...";
    }

    return result;
}
