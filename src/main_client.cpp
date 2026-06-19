#include <boost/asio.hpp>

#include <iostream>
#include <sstream>
#include <stdexcept>
#include <algorithm>
#include <string>

using boost::asio::ip::tcp;

static std::string read_line(tcp::socket& socket) {
    boost::asio::streambuf buffer;
    boost::asio::read_until(socket, buffer, '\n');

    std::istream input(&buffer);
    std::string line;
    std::getline(input, line);

    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }

    return line;
}

static std::string read_exactly(tcp::socket& socket, std::size_t size) {
    std::string data(size, '\0');
    if (size > 0) {
        boost::asio::read(socket, boost::asio::buffer(data.data(), size));
    }
    return data;
}

static void print_usage() {
    std::cerr
        << "Usage:\n"
        << "  motd-client <host> <port> read\n"
        << "  motd-client <host> <port> write <message>\n"
        << "  motd-client <host> <port> shutdown\n";
}

int main(int argc, char* argv[]) {
    if (argc < 4) {
        print_usage();
        return 1;
    }

    const std::string host = argv[1];
    const std::string port = argv[2];
    const std::string operation = argv[3];

    try {
        boost::asio::io_context io;
        tcp::resolver resolver(io);
        tcp::socket socket(io);

        boost::asio::connect(socket, resolver.resolve(host, port));

        if (operation == "read") {
            const std::string command = "READ\n";
            boost::asio::write(socket, boost::asio::buffer(command));

            boost::asio::streambuf buffer;
            boost::asio::read_until(socket, buffer, '\n');

            std::istream input(&buffer);

            std::string response;
            std::getline(input, response);

            if (!response.empty() && response.back() == '\r') {
                response.pop_back();
            }

            std::istringstream ss(response);
            std::string status;
            std::size_t size = 0;
            ss >> status >> size;

            if (status != "rOK" && status != "wOK") {
                std::cerr << response << "\n";
                return 1;
            }

            std::string message;
            message.resize(size);

            std::size_t copied = 0;

            const std::size_t available = std::min<std::size_t>(buffer.size(), size);

            if (available > 0) {
                input.read(message.data(), static_cast<std::streamsize>(available));
                copied = static_cast<std::size_t>(input.gcount());
            }

            if (copied < size) {
                boost::asio::read(
                    socket,
                    boost::asio::buffer(message.data() + copied, size - copied)
                );
            }

            std::cout << "Client Read " << message << "\n";
            return 0;
        }

        if (operation == "write") {
            if (argc < 5) {
                std::cerr << "Missing message\n";
                return 1;
            }

            std::ostringstream message_stream;
            for (int i = 4; i < argc; ++i) {
                if (i > 4) {
                    message_stream << ' ';
                }
                message_stream << argv[i];
            }

            const std::string message = message_stream.str();

            const std::string request = "WRITE " + message + "\n";
            
            std::cout << "Client " << request ;
            boost::asio::write(socket, boost::asio::buffer(request));

            std::cout << read_line(socket) << "\n";
            return 0;
        }

        if (operation == "shutdown") {
            const std::string command = "SHUTDOWN\n";
            boost::asio::write(socket, boost::asio::buffer(command));

            std::cout << read_line(socket) << "\n";
            return 0;
        }

        print_usage();
        return 1;
    } catch (const std::exception& ex) {
        std::cerr << "Client error: " << ex.what() << "\n";
        return 1;
    }
}
