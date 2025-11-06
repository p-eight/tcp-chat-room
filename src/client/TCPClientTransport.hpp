#pragma once

#include "../common/Interfaces/ITransport.hpp"
#include "../common/Interfaces/ILogger.hpp"
#include "../common/Interfaces/ISession.hpp"
#include "../common/Interfaces/ISessionInfo.hpp"
#include "../common/Interfaces/ISessionEventHandler.hpp"

#define _FNC_LOG_ "[" __FUNCTION__ "] "

class TCPClientTransport : public IClientTransport
{
public:
    TCPClientTransport(std::shared_ptr<ILogger> logger) :
    m_logger(logger),
    m_clientEventHandler(nullptr),
    m_isRunning(false),
    m_isConnected(false),
    m_io_context(),
    m_socket(m_io_context)
    {
        m_logger->info(_FNC_LOG_ "created.");
    }

    ~TCPClientTransport()
    {
        stop();
        m_logger->info(_FNC_LOG_ "destroyed.");
    }

    void start() override
    {
        if (m_isRunning.exchange(true))
        {
            m_logger->error(_FNC_LOG_ "Transport already started.");
            return;
        }
        
        m_logger->info(_FNC_LOG_ "Transport starting.");
        m_work_guard.emplace(asio::make_work_guard(m_io_context));
        m_io_context.run();
        m_logger->info(_FNC_LOG_ "Transport not running.");
    }

    void stop() override
    {
        if(!m_isRunning.exchange(false))
        {
            m_logger->error(_FNC_LOG_ "Transport already stopped.");
            return;
        }

        m_logger->info(_FNC_LOG_ "Transport stopping.");

        // Wait for pending sends to finish OR for disconnect to complete.
        {
            std::unique_lock<std::mutex> lock(m_sendMutex);
            m_sendCv.wait(lock, [this]() {
                return m_activeSends.load(std::memory_order_relaxed) == 0 || !m_isConnected.load();
                });
        }

        if (m_work_guard)
        {
            m_work_guard->reset(); // signals that no more work will be posted
            m_work_guard.reset(); 
            m_logger->info(_FNC_LOG_ "work guard reset");
        }
        m_io_context.stop();
        m_io_context.restart();
        m_logger->info(_FNC_LOG_ "Transport stopped (io_context signaled to exit).");
    }

    bool is_running() const override { return m_isRunning.load(); }

    asio::awaitable<void> connect(const std::string& host, int port) override;
    asio::awaitable<void> disconnect() override;
    bool is_connected() const override { return m_isConnected.load(); };
    asio::awaitable<void> send_to_server(const std::vector<uint8_t>& data) override;
    std::shared_ptr<ISession> get_server_session() override { return m_serverSession; };
    void set_event_handler(std::shared_ptr<IClientEventHandler> handler) override 
    { 
        m_clientEventHandler = handler;
        m_logger->info(_FNC_LOG_ "Event handler set.");
    };
    
    asio::io_context& get_io_context() { return m_io_context; }

private:
    std::shared_ptr<ILogger> m_logger;
    std::shared_ptr<IClientEventHandler> m_clientEventHandler;
    std::shared_ptr<ISession> m_serverSession;
    std::atomic<bool> m_isRunning;
    std::atomic<bool> m_isConnected;
    asio::io_context m_io_context;
    std::optional<asio::executor_work_guard<asio::io_context::executor_type>> m_work_guard;
    asio::ip::tcp::socket m_socket;

    std::atomic<int> m_activeSends{ 0 };
    std::mutex m_sendMutex;
    std::condition_variable m_sendCv;
};