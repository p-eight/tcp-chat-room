#pragma once

#include "../common/Interfaces/ITransport.hpp"
#include "../common/Interfaces/ILogger.hpp"
#include "../common/Interfaces/IClientPool.hpp"
#include "../common/Interfaces/ISessionPoolNotifier.hpp"
#include <atomic>
#include <thread>
#include <memory>
#include "../common/asio/asio.hpp"

#define _FNC_LOG_ "[" __FUNCTION__ "] "

class TCPServerTransport : public IServerTransport
{
public:
    TCPServerTransport(std::shared_ptr<ILogger> logger) : \
    m_logger(logger), m_port(-1), m_isRunning(false), m_acceptor(m_io_context), m_session_id("01234")
    {}

    ~TCPServerTransport()
    {
        m_logger->critical(_FNC_LOG_ "Shutting down.");
        stop();
        m_logger->critical(_FNC_LOG_ "end.");
    }

    // ITransport
    void start() override;
    void stop() override;
    bool is_running() const override { return m_isRunning.load(); }

    // IServerTransport
    void configure(int port) override { m_port = port; }
    size_t get_active_connections() const override { return 0; }
    void broadcast_to_all(const std::vector<uint8_t>& data) override {};
    void broadcast_except_to(const std::vector<uint8_t>& data, const std::string& client_id) override;
    bool send_to_client(const std::vector<uint8_t>& data, const std::string& client_id) override;
    std::vector<std::shared_ptr<ISession>> get_client_sessions() override { return m_clientPool->get_sessions(); }
    void set_event_handler(std::shared_ptr<IServerEventHandler> handler) override 
    {
        m_eventHandler = std::move(handler);
        m_logger->info(_FNC_LOG_ "Event handler set.");
        if(m_clientPool)
        {
            m_clientPool->set_event_handler(m_eventHandler);
        }
    }
    void set_client_pool(std::shared_ptr<IClientPool> pool) { m_clientPool = std::move(pool); }
    void set_pool_notifier(std::shared_ptr<ISessionPoolNotifier> notifier) { m_PoolNotifier = std::move(notifier); }


private:
    const std::string m_session_id;
    std::shared_ptr<ILogger> m_logger;
    std::atomic<bool> m_isRunning;
    int m_port;
    std::shared_ptr<IClientPool> m_clientPool;
    std::shared_ptr<ISessionPoolNotifier> m_PoolNotifier;
    std::shared_ptr<IServerEventHandler> m_eventHandler;

    /* asio components */
    asio::io_context m_io_context;
    asio::ip::tcp::acceptor m_acceptor;
    std::unique_ptr<asio::executor_work_guard<asio::io_context::executor_type>> m_work_guard;

    void configure_acceptor();
    std::thread m_server_thread;
    asio::awaitable<void> accept_connections();
    asio::awaitable<void> handle_client(asio::ip::tcp::socket socket);
    
};