#include <iostream>
#include <chrono>
#include <thread>
#include "spdlogger.hpp"
#include "TCPServerTransport.hpp"
#include "TCPClientPool.hpp"
#include "SessionEventHandler.hpp"
#include "Server.hpp"

int main(int argc, char *argv[])
{
    std::shared_ptr<ILogger> logger = std::make_shared<spdlogger>();

    logger->info("Hello, World! >> Server here");
    logger->info("Logger initialized successfully");
    logger->info("[{}] -> [{}]", argc, argv[0]);

    auto tcpTransport = std::make_unique< TCPServerTransport>(logger);

    auto clientPool = std::make_shared<TCPClientPool>(logger);
    tcpTransport->configure(8080);
    tcpTransport->set_client_pool(clientPool);
    if (auto notifier = std::dynamic_pointer_cast<ISessionPoolNotifier>(clientPool)) {
        tcpTransport->set_pool_notifier(std::move(notifier));
    }
    else {
        logger->error("clientPool does not implement ISessionPoolNotifier");
    }


    auto server = std::make_shared<Server>(std::move(tcpTransport), logger);

    server->run();
    constexpr auto wait_duration = std::chrono::minutes(10);
    std::this_thread::sleep_for(wait_duration);
    /* auto server = TCPTransport::instance();
    try {
        // Configure and start server
        server->configure(8080, logger);
        server->start_server();
        
        logger->info("Server started successfully on port 8080");
        logger->info("Server will run for 10 minutes...");
        
        const auto start_time = std::chrono::high_resolution_clock::now();
        
        // Wait for 10 minutes (600 seconds)
        constexpr auto wait_duration = std::chrono::minutes(10);
        std::this_thread::sleep_for(wait_duration);
        
        const auto end_time = std::chrono::high_resolution_clock::now();
        const auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(end_time - start_time);
        
        logger->info("10 minutes elapsed (actual: {} seconds). Shutting down server...", elapsed.count());
        
        // Graceful shutdown
        server->stop_server();
        logger->info("Server shutdown completed");
        
        return 0;
    }
    catch (const std::exception& e) {
        logger->error("Server error: {}", e.what());
        
        // Ensure cleanup on error
        try {
            server->stop_server();
        }
        catch (const std::exception& cleanup_error) {
            logger->error("Error during cleanup: {}", cleanup_error.what());
        }
        
        return 1;
    } */
}