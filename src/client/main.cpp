#include <iostream>
#include <chrono>
#include "spdlogger.hpp"
#include "TCPClient.hpp"
#include "SimpleEventHandler.hpp"

int main(int argc, char *argv[])
{
    // Suppress unused parameter warnings
    (void)argc;
    (void)argv;

    // Create logger
    std::shared_ptr<ILogger> logger = std::make_shared<spdlogger>();
    logger->info("Client application started.");
    
    // Create TCP client
    auto client = std::make_unique<TCPClient>(logger);
    
    // Set event handler
    auto eventHandler = std::make_shared<SimpleEventHandler>(logger);
    client->set_event_handler(eventHandler);

    // Connect to server (synchronous call with 10 second timeout)
    if (!client->connect("127.0.0.1", 8080, 100))
    {
        logger->error("Failed to connect to server.");
        return 1;
    }

    logger->info("Successfully connected to server!");

    // Send some data
    std::string hello("Hello from client!");
    if (client->send(hello))
    {
        logger->info("Message sent: {}", hello);
    }

    // Wait a bit to receive responses
    std::this_thread::sleep_for(std::chrono::seconds(1));

    // Send another message
    std::string goodbye("Goodbye from client!");
    if (client->send(goodbye))
    {
        logger->info("Message sent: {}", goodbye);
    }

    // Wait before disconnecting
    std::this_thread::sleep_for(std::chrono::seconds(5));

    // Disconnect (automatic cleanup in destructor, but can be called explicitly)
    client->disconnect();
    
    logger->info("Client application end.");
    return 0;
}
