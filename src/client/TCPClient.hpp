#pragma once

#include <thread>
#include <memory>
#include <string>
#include <vector>
#include <atomic>
#include <chrono>
#include "TCPClientTransport.hpp"
#include "../common/Interfaces/ILogger.hpp"
#include "../common/Interfaces/ISessionEventHandler.hpp"
#include "../common/asio/asio.hpp"

#define _FNC_LOG_ "[" __FUNCTION__ "] "

/**
 * @brief High-level TCP client that provides synchronous interface
 * 
 * This class wraps TCPClientTransport and manages the io_context thread,
 * providing a simple synchronous API for connecting, sending, and receiving data.
 */
class TCPClient
{
public:
    explicit TCPClient(std::shared_ptr<ILogger> logger)
        : m_logger(logger)
        , m_transport(std::make_unique<TCPClientTransport>(logger))
        , m_isRunning(false)
    {
        m_logger->info(_FNC_LOG_ "TCPClient created.");
    }

    ~TCPClient()
    {
        disconnect();
        m_logger->info(_FNC_LOG_ "TCPClient destroyed.");
    }

    // Delete copy constructor and assignment
    TCPClient(const TCPClient&) = delete;
    TCPClient& operator=(const TCPClient&) = delete;

    /**
     * @brief Set the event handler for client events
     * @param handler Event handler implementation
     */
    void set_event_handler(std::shared_ptr<IClientEventHandler> handler)
    {
        m_transport->set_event_handler(handler);
    }

    /**
     * @brief Connect to a server (synchronous)
     * @param host Server hostname or IP address
     * @param port Server port
     * @param timeout_seconds Connection timeout in seconds (default: 10)
     * @return true if connected successfully, false otherwise
     */
    bool connect(const std::string& host, int port, int timeout_seconds = 100)
    {
        if (m_isRunning.load())
        {
            m_logger->error(_FNC_LOG_ "Already connected or connecting.");
            return false;
        }

        m_logger->info(_FNC_LOG_ "Connecting to {}:{}...", host, port);


        // Start the io_context thread
        m_isRunning.store(true);
        m_ioThread = std::thread([this]() {
            m_logger->info("[TCPClient::IO_Thread] Starting io_context...");
            m_transport->start();
            m_logger->info("[TCPClient::IO_Thread] io_context stopped.");
            });

        // Give the thread a moment to start
        std::this_thread::sleep_for(std::chrono::milliseconds(100));

        // Spawn the connect coroutine
        std::atomic<bool> connect_completed{false};
        std::atomic<bool> connect_success{false};
        std::string error_message;

        asio::co_spawn(
            m_transport->get_io_context(),
            m_transport->connect(host, port),
            [&](std::exception_ptr e) {
                if (e)
                {
                    try
                    {
                        std::rethrow_exception(e);
                    }
                    catch (const std::exception& ex)
                    {
                        error_message = ex.what();
                        m_logger->error(_FNC_LOG_ "Connection failed: {}", ex.what());
                        connect_success.store(false);
                    }
                }
                else
                {
                    m_logger->info(_FNC_LOG_ "Connected successfully.");
                    connect_success.store(true);
                }
                connect_completed.store(true);
            }
        );

        // Wait for connection to complete or timeout
        auto start_time = std::chrono::steady_clock::now();
        while (!connect_completed.load())
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
            
            auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
                std::chrono::steady_clock::now() - start_time
            ).count();
            
            if (elapsed >= timeout_seconds)
            {
                m_logger->error(_FNC_LOG_ "Connection timeout after {} seconds.", timeout_seconds);
                disconnect();
                return false;
            }
        }

        if (!connect_success.load())
        {
            m_logger->error(_FNC_LOG_ "Connection failed: {}", error_message);
            disconnect();
            return false;
        }

        return true;
    }

    /**
     * @brief Disconnect from the server
     */
    void disconnect()
    {
        if (!m_isRunning.load())
        {
            return;
        }

        m_logger->info(_FNC_LOG_ "Disconnecting...");

        // Spawn disconnect coroutine
        if (m_transport->is_connected())
        {
            asio::co_spawn(
                m_transport->get_io_context(),
                m_transport->disconnect(),
                asio::detached
            );

            // Give it a moment to disconnect gracefully
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
        }

        // Stop the transport
        m_transport->stop();
        m_isRunning.store(false);

        // Wait for io_context thread to finish
        if (m_ioThread.joinable())
        {
            m_ioThread.join();
        }

        m_logger->info(_FNC_LOG_ "Disconnected.");
    }

    /**
     * @brief Send data to the server
     * @param data Data to send
     * @return true if send was initiated successfully, false otherwise
     */
    bool send(std::vector<uint8_t> data)
    {
        if (!is_connected())
        {
            m_logger->error(_FNC_LOG_ "Not connected. Cannot send data.");
            return false;
        }

        m_logger->debug(_FNC_LOG_ "Sending {} bytes...", data.size());

        // Move 'data' into the coroutine's frame so it stays alive until the operation completes.
        asio::co_spawn(
            m_transport->get_io_context(),
            // capture transport pointer and logger by value, capture data by move
            [transport = m_transport.get(), logger = m_logger, data = std::move(data)]() mutable -> asio::awaitable<void>
            {
                try
                {
                    // pass data as const& to match the interface
                    co_await transport->send_to_server(data);
                }
                catch (const std::exception& ex)
                {
                    // We can't use _FNC_LOG_ inside this lambda because it's a macro,
                    // but we can log here the same way as other places.
                    if (logger)
                        logger->error("[TCPClient::send wrapper] Send failed: {}", ex.what());
                }
            },
            asio::detached
        );

        return true;
    }

    /**
     * @brief Send string data to the server
     * @param message String message to send
     * @return true if send was initiated successfully, false otherwise
     */
    bool send(const std::string& message)
    {
        std::vector<uint8_t> data(message.begin(), message.end());
        return send(data);
    }

    /**
     * @brief Check if connected to server
     * @return true if connected, false otherwise
     */
    bool is_connected() const
    {
        return m_transport->is_connected();
    }

    /**
     * @brief Check if the client is running (io_context thread is active)
     * @return true if running, false otherwise
     */
    bool is_running() const
    {
        return m_isRunning.load();
    }

    /**
     * @brief Get the underlying transport (for advanced usage)
     * @return Pointer to TCPClientTransport
     */
    TCPClientTransport* get_transport()
    {
        return m_transport.get();
    }

private:
    std::shared_ptr<ILogger> m_logger;
    std::unique_ptr<TCPClientTransport> m_transport;
    std::thread m_ioThread;
    std::atomic<bool> m_isRunning;
};
