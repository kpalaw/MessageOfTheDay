#pragma once

#include "Logger.hpp"
#include "MessageStore.hpp"

#include <atomic>
#include <boost/asio.hpp>
#include <memory>
#include <mutex>

class Session {
public:
    using tcp = boost::asio::ip::tcp;
    
    Session(tcp::socket socket,
            MessageStore& store,
            Logger& logger,
            std::atomic_bool& shutdown_requested,
            std::mutex& write_transaction_mutex);

    void run();

private:
    void handle_read();
    void handle_write(const std::string& command_line);
    void handle_shutdown();
    void send_line(const std::string& line);
    std::string read_exactly(std::size_t size);
    std::string client_ip() const;

    tcp::socket socket_;
    MessageStore& store_;
    Logger& logger_;
    std::atomic_bool& shutdown_requested_;
    std::mutex& write_transaction_mutex_;
};
