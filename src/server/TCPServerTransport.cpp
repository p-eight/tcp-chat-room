#include "TCPServerTransport.hpp"
#include <chrono>
#include "TCPDataChannel.hpp"
#include "TCPClientSession.hpp"

void TCPServerTransport::start()
{
    if (m_isRunning.exchange(true))
    {
        m_logger->error(_FNC_LOG_ "Transport already started.");
        return;
    }
    else if (m_port == -1)
    {
        m_logger->error(_FNC_LOG_ "Server is not configured. Call configure(..) first.");
        return;
    }

    m_logger->info(_FNC_LOG_ "Server starting...");

    configure_acceptor();

    m_work_guard = std::make_unique<asio::executor_work_guard<asio::io_context::executor_type>>(asio::make_work_guard(m_io_context));

    m_server_thread = std::thread([this]()
        {
            m_logger->info("[TCPServerTransport::ServerThread] Server started");
            asio::co_spawn(m_io_context, accept_connections(), asio::detached);
            if (m_eventHandler)
            {
                m_eventHandler->on_session_started(m_session_id);
            }
            m_io_context.run();
            m_logger->info("[TCPServerTransport::ServerThread] Server stopped");
        });

        
    m_logger->info(_FNC_LOG_ "Server running!");
}

void TCPServerTransport::stop()
{
    if (!m_isRunning.exchange(false))
    {
        m_logger->error(_FNC_LOG_ "Transport already stopped.");
        return;
    }

    {
        m_clientPool->stop_all();
        m_clientPool.reset();
    }

    std::error_code ec;
    m_acceptor.close(ec);
    if (ec)
    {
        m_logger->error(_FNC_LOG_ "Error closing acceptor : {}", ec.message());
    }
    
    if (m_work_guard)
    {
        m_work_guard.reset();
        m_logger->info(_FNC_LOG_ "work guard destroyed");
    }

    if (m_server_thread.joinable())
    {
        m_logger->info(_FNC_LOG_ "joining server thread");
        m_server_thread.join();
        m_logger->info(_FNC_LOG_ "server thread ended");
    }

    m_io_context.restart();

    if (m_eventHandler)
    {
        m_eventHandler->on_session_stopped(m_session_id);
    }

    m_logger->info(_FNC_LOG_ "Server stopped!");
}

void TCPServerTransport::configure_acceptor()
{
    m_logger->critical(_FNC_LOG_ "Server configured at port {}", m_port);

    asio::ip::tcp::endpoint endpoint(asio::ip::tcp::v4(), static_cast<asio::ip::port_type>(m_port));
    m_acceptor.open(endpoint.protocol());
    m_acceptor.set_option(asio::ip::tcp::acceptor::reuse_address(true));
    m_acceptor.set_option(asio::socket_base::receive_buffer_size(8192));
    m_acceptor.set_option(asio::socket_base::send_buffer_size(8192));
    m_acceptor.set_option(asio::socket_base::keep_alive(true));
    m_acceptor.bind(endpoint);
    m_acceptor.listen(128);
}

asio::awaitable<void> TCPServerTransport::accept_connections()
{
    m_logger->info(_FNC_LOG_ "Started accepting connections...");
    
    while(m_isRunning.load())
    {
        try
        {
            auto socket = co_await m_acceptor.async_accept(asio::use_awaitable);

            asio::co_spawn(m_io_context, handle_client(std::move(socket)), asio::detached);
        }
        catch(const std::exception& e)
        {
            m_logger->error(_FNC_LOG_ "Accept error : {}", e.what());
            asio::steady_timer timer(m_io_context, std::chrono::milliseconds(10));
            timer.wait();

        }
    }
    
    m_logger->info(_FNC_LOG_ "Stopped accepting connections");
}

asio::awaitable<void> TCPServerTransport::handle_client(asio::ip::tcp::socket socket)
{
    auto dataChannel = std::make_shared<TCPDataChannel>(std::move(socket), m_logger);
    auto session = std::make_shared<TCPClientSession>(dataChannel, nullptr, m_PoolNotifier, m_logger);
    m_clientPool->add_session(session);

    session->start();

    co_return;
}

void TCPServerTransport::broadcast_except_to(const std::vector<uint8_t>& data, const std::string& client_id)
{
    if (!m_clientPool->size())
    {
        m_logger->error(_FNC_LOG_ "Session Pool is empty");
    }

    auto sessions = m_clientPool->get_sessions();

    auto sending_session = m_clientPool->find_session(client_id);

    for (const auto& session : sessions)
    {
        if (sending_session == session)
        {
            continue;
        }
        else if (session->is_active())
        {
            auto channel = session->get_data_channel();
            asio::co_spawn(
                channel->get_executor(),
                channel->write_data(data),
                [this, session](std::exception_ptr e) {
                    if (e) {
                        try {
                            std::rethrow_exception(e);
                        }
                        catch (const std::exception& ex) {
                            m_logger->error(_FNC_LOG_ "Broadcast send error to {}: {}",
                                __FUNCTION__, session->get_session_info()->get_remote_endpoint(), ex.what());
                        }
                    }
                }
            );
        }


    }
}

bool TCPServerTransport::send_to_client(const std::vector<uint8_t>& data, const std::string& client_id)
{
    return false;
}
