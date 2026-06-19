#include "Session.hpp"

#include <boost/asio/read_until.hpp>
#include <boost/asio/write.hpp>
#include <iostream>
#include <sstream>
#include <stdexcept>

Session::Session(tcp::socket socket,
                 MessageStore& store,
                 Logger& logger,
                 std::atomic_bool& shutdown_requested,
                 std::mutex& write_transaction_mutex)
    : socket_(std::move(socket)),
      store_(store),
      logger_(logger),
      shutdown_requested_(shutdown_requested),
      write_transaction_mutex_(write_transaction_mutex) {}

void Session::run() {
    try {
        boost::asio::streambuf buffer;
        boost::asio::read_until(socket_, buffer, '\n');

        std::istream input(&buffer);
        std::string command_line;
        std::getline(input, command_line);

        if (!command_line.empty() && command_line.back() == '\r') {
            command_line.pop_back();
        }

        if (command_line == "READ") {
            handle_read();
        } else if (command_line.rfind("WRITE ", 0) == 0) {
            handle_write(command_line);
        } else if (command_line == "SHUTDOWN") {
            handle_shutdown();
        } else {
            send_line("ERROR Unknown command");
            logger_.log_error(client_ip(), "Unknown command: " + command_line);
        }
    } catch (const std::exception& ex) {
        logger_.log_error(client_ip(), ex.what());
    }
}

void Session::handle_read() {
    const std::string message = store_.read();

    logger_.log_read(client_ip());
    send_line("rOK " + std::to_string(message.size()));
    boost::asio::write(socket_, boost::asio::buffer(message));
}

void Session::handle_write(const std::string& command_line) {
    const std::string prefix = "WRITE ";

    if (command_line.rfind(prefix, 0) != 0) {
        send_line("ERROR Invalid WRITE command");
        return;
    }

    const std::string message = command_line.substr(prefix.size());

    {
        std::lock_guard<std::mutex> lock(write_transaction_mutex_);

        store_.write(message);
        logger_.log_write(client_ip(), message.size(), message);
    }

    send_line("wOK");
}

void Session::handle_shutdown() {
    logger_.log_shutdown(client_ip());
    shutdown_requested_.store(true);
    send_line("OK Server shutting down");
}

void Session::send_line(const std::string& line) {
    const std::string output = line + "\n";
    boost::asio::write(socket_, boost::asio::buffer(output));
}


std::string Session::read_exactly(std::size_t size) {
    std::string data(size, '\0');
    boost::asio::read(socket_, boost::asio::buffer(&data[0], size));
    return data;
}

std::string Session::client_ip() const {
    try {
        return socket_.remote_endpoint().address().to_string();
    } catch (...) {
        return "unknown";
    }
}
