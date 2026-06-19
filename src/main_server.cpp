#include "Logger.hpp"
#include "MessageStore.hpp"
#include "Session.hpp"

#include <atomic>
#include <vector>
#include <boost/asio.hpp>
#include <chrono>
#include <iostream>
#include <memory>
#include <thread>
#include <csignal>
#include <queue>
#include <condition_variable>
#include <mutex>


std::atomic_bool g_signal_shutdown_requested{false};

void handle_signal(int) {
    g_signal_shutdown_requested.store(true);
}


int main(int argc, char* argv[]) {
    std::signal(SIGINT, handle_signal);
    std::signal(SIGTERM, handle_signal);
    
    if (argc != 4) {
        std::cerr << "Usage: motd-server <port> <message-file> <log-file>\n";
        return 1;
    }

    try {
        const unsigned short port = static_cast<unsigned short>(std::stoi(argv[1]));
        const std::string message_file = argv[2];
        const std::string log_file = argv[3];

        boost::asio::io_context io;
        boost::asio::ip::tcp::acceptor acceptor(
            io,
            boost::asio::ip::tcp::endpoint(boost::asio::ip::tcp::v4(), port)
        );
        acceptor.non_blocking(true);

        MessageStore store(message_file);
        Logger logger(log_file);
        std::mutex write_transaction_mutex;
        std::atomic_bool shutdown_requested{false};
        std::queue<boost::asio::ip::tcp::socket> socket_queue;
        std::mutex queue_mutex;
        std::condition_variable queue_cv;
        std::atomic_bool stop_workers{false};
        const std::size_t worker_count = 4;
        std::vector<std::thread> workers;

        std::cout << "MOTD server listening on port " << port << "\n";
        
        for (std::size_t i = 0; i < worker_count; ++i) {
            workers.emplace_back([  &io,
                                    &socket_queue,
                                    &queue_mutex,
                                    &queue_cv,
                                    &stop_workers,
                                    &store,
                                    &logger,
                                    &shutdown_requested,
                                    &write_transaction_mutex]() 
            {
                while (true) {
                    boost::asio::ip::tcp::socket client_socket(io);

                    {
                        std::unique_lock<std::mutex> lock(queue_mutex);

                        queue_cv.wait(lock, [&]() {
                            return stop_workers.load() || !socket_queue.empty();
                        });

                        if (stop_workers.load() && socket_queue.empty()) {
                            return;
                        }

                        client_socket = std::move(socket_queue.front());
                        socket_queue.pop();
                    }

                    Session session(
                        std::move(client_socket),
                        store,
                        logger,
                        shutdown_requested,
                        write_transaction_mutex
                    );

                    session.run();
                }
            });
        }

        while (!shutdown_requested.load() && !g_signal_shutdown_requested.load()) {
            boost::asio::ip::tcp::socket socket(io);

            boost::system::error_code ec;
            acceptor.accept(socket, ec);

            if (ec == boost::asio::error::would_block ||
                ec == boost::asio::error::try_again) {
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
                continue;
            }

            if (ec) {
                if (!shutdown_requested.load()) {
                    std::cerr << "Accept error: " << ec.message() << "\n";
                }
                continue;
            }

            {
                std::lock_guard<std::mutex> lock(queue_mutex);
                socket_queue.push(std::move(socket));
            }

            queue_cv.notify_one();

        } //end while

        acceptor.close();

        if (g_signal_shutdown_requested.load()) {
            std::cout
                << "SIGINT/SIGTERM received. Exiting gracefully..."
                << std::endl;
        }

        {
            std::lock_guard<std::mutex> lock(queue_mutex);
            stop_workers.store(true);
        }

        queue_cv.notify_all();

        std::cout << "Waiting for worker threads to finish...\n";

        for (auto& worker : workers) {
            if (worker.joinable()) {
                worker.join();
            }
        }

        store.wait_until_idle();

        std::cout << "All worker threads finished\n";
        std::cout << "MOTD server stopped\n";
        return 0;

    } catch (const std::exception& ex) {
        std::cerr << "Server error: " << ex.what() << "\n";
        return 1;
    }
}
