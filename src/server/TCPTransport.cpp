#include "TCPTransport.hpp"
#include <iostream>

#define _FNC_LOG_ "[" __FUNCTION__ "] "

TCPTransport::~TCPTransport()
{
    stop_server();
}

void TCPTransport::configure_acceptor()
{
    m_logger->critical(_FNC_LOG_ "Server configured at port {}", m_port);

    asio::ip::tcp::endpoint endpoint(asio::ip::tcp::v4(), m_port);
    m_acceptor.open(endpoint.protocol());
    m_acceptor.set_option(asio::ip::tcp::acceptor::reuse_address(true));
    m_acceptor.set_option(asio::socket_base::receive_buffer_size(8192));
    m_acceptor.set_option(asio::socket_base::send_buffer_size(8192));
    m_acceptor.set_option(asio::socket_base::keep_alive(true));
    m_acceptor.bind(endpoint);
    m_acceptor.listen(128);
}

void TCPTransport::configure(int port, std::shared_ptr<ILogger> logger)
{
    if (m_server_running)
    {
        m_logger->error(_FNC_LOG_ "Server is running, stop it before configure again.");
        return;
    }
    else if (0 == port || nullptr == logger)
    {
        std::cout << _FNC_LOG_ "Invalid values for configuration" << std::endl << std::flush;
    }

    m_port = port;
    m_logger = logger;
    configure_acceptor();
}

void TCPTransport::start_server()
{
    if (m_server_running.exchange(true))
    {
        m_logger->error(_FNC_LOG_ "Server is already running.");
        return;
    }

    if(!m_logger)
    {
        throw std::runtime_error(_FNC_LOG_ "Server not configured, call configure(..) first.");
    }

    m_logger->info(_FNC_LOG_ "Starting server at {}.", m_port);
    
    // make sure that the server keeps running even if there is no work pending
    // creates before worker thread 
    m_work_guard = std::make_unique<asio::executor_work_guard<asio::io_context::executor_type>>(
        asio::make_work_guard(m_io_context)
    );

    m_server_thread = std::make_unique<std::thread>([this] (){
        m_logger->info("[TCPTransport::ServerThread] thread started!");

        asio::co_spawn(m_io_context, accept_connections(), asio::detached);

        m_io_context.run();

        m_logger->info("[TCPTransport::ServerThread] thread stopped!");
    });

    m_logger->info(_FNC_LOG_ "Server thread created.");
}

void TCPTransport::stop_server()
{
    if (!m_server_running.exchange(false)) 
    {
        m_logger->error(_FNC_LOG_ "Server is already stopped.");
        return; // Already stopped
    }
    
    m_logger->info(_FNC_LOG_ "Stopping server...");
    
    // Close all sessions first
    {
        std::lock_guard<std::mutex> lock(m_sessions_mutex);
        for (auto& session : m_sessions) {
            session->close();
        }
        m_sessions.clear();
    }
    
    // Close acceptor
    std::error_code ec;
    m_acceptor.close(ec);
    if (ec) {
        m_logger->error(_FNC_LOG_ "Error closing acceptor: {}", ec.message());
    }
    
    // CRITICAL: Destroy work guard to allow io_context.run() to exit
    if(m_work_guard)
    {
        m_work_guard.reset();
        m_logger->info(_FNC_LOG_ "m_work_guard destroyed");
    }
    
    // Wait for server thread to finish
    if (m_server_thread && m_server_thread->joinable()) {
        m_server_thread->join();
        m_server_thread.reset();
    }
    
    // Reset io_context for potential restart
    m_io_context.restart();
    
    // Wake up any threads waiting on receive()
    m_sessions_cv.notify_all();
    
    m_logger->info(_FNC_LOG_ "Server stopped");
}

asio::awaitable<void> TCPTransport::accept_connections()
{
    m_logger->info(_FNC_LOG_ "Accepting connections...");
    
    while (m_server_running)
    {
        try
        {
            auto socket = co_await m_acceptor.async_accept(asio::use_awaitable);

            asio::co_spawn(m_io_context, handle_client(std::move(socket)), asio::detached);
        }
        catch (const std::exception& e)
        {
            if (m_server_running)
            {
                m_logger->error(_FNC_LOG_ "Accept error : {}", e.what());
                // Brief pause before retrying
                asio::steady_timer timer(m_io_context, std::chrono::milliseconds(10));
                timer.wait();
            }
        }
    }
    
    m_logger->info(_FNC_LOG_ "Stop accepting connections...");
}

asio::awaitable<void> TCPTransport::handle_client(asio::ip::tcp::socket socket)
{
    /*  weak_from_this is a member of std::enable_shared_from_this,
        returns a std::weak_ptr to the current object
    */
   auto session = std::make_shared<TCPSession>(std::move(socket), m_logger, weak_from_this());
   try
   {
        co_await session->start();
   }
   catch(const std::exception &e)
   {
        m_logger->info(_FNC_LOG_ "Exception : {}", e.what());
   }
}

size_t TCPTransport::get_active_connections()
{
    std::lock_guard<std::mutex> lock(m_sessions_mutex);
    return m_sessions.size();
}

void TCPTransport::send(const std::vector<uint8_t>& data)
{
    return;
};

std::vector<uint8_t> TCPTransport::receive()
{
    return std::vector<uint8_t>();
};

void TCPTransport::close()
{
    m_logger->info(_FNC_LOG_ "Close requested");
    stop_server();
}

void TCPTransport::add_session(std::shared_ptr<TCPSession> session)
{
    std::lock_guard<std::mutex> lock(m_sessions_mutex);
    m_sessions.insert(session);
    m_logger->info(_FNC_LOG_ "Session added. Total : {}", m_sessions.size());
}

void TCPTransport::remove_session(std::shared_ptr<TCPSession> session)
{
    std::lock_guard<std::mutex> lock(m_sessions_mutex);
    auto it = m_sessions.find(session);
    if(it != m_sessions.end())
    {
        m_sessions.erase(it);
        m_logger->info(_FNC_LOG_ "Session removed. Total : {}", m_sessions.size());
    }

}
void TCPTransport::on_client_connected(std::shared_ptr<TCPSession> session) {
    add_session(session);
    
    std::string endpoint = session->get_remote_endpoint();
    m_logger->info(_FNC_LOG_ "Client {} connected", endpoint);
}

void TCPTransport::on_client_disconnected(std::shared_ptr<TCPSession> session) {
    std::string endpoint = session->get_remote_endpoint();
    m_logger->info(_FNC_LOG_ "Client {} disconnected", endpoint);
    remove_session(session);
    
}

void TCPTransport::on_raw_data_received(const std::vector<uint8_t>& message, std::shared_ptr<TCPSession> from_session) {
    // Add message to queue for receive() method
    {
        std::lock_guard<std::mutex> lock(m_messages_mutex);
        //m_received_messages.push(message);
    }
    //m_messages_cv.notify_one();
    
    // Log received message
    std::string endpoint = from_session->get_remote_endpoint();    
    // Echo message back to all clients (broadcast)
    broadcast_to_all(message);
}

void TCPTransport::broadcast_to_all(const std::vector<uint8_t>& data) {
    std::lock_guard<std::mutex> lock(m_sessions_mutex);
    
    if (m_sessions.empty()) {
        m_logger->debug(_FNC_LOG_ "No clients to broadcast to");
        return;
    }
    
    m_logger->info(_FNC_LOG_ "Broadcasting {} bytes to {} clients", data.size(), m_sessions.size());
    
    // Send to all connected sessions
    for (auto& session : m_sessions) {
        if (session->is_connected()) {
            // Send asynchronously (fire and forget)
            asio::co_spawn(
                m_io_context,
                session->write_raw_data(data),
                [this, session](std::exception_ptr e) {
                    if (e) {
                        try {
                            std::rethrow_exception(e);
                        }
                        catch (const std::exception& ex) {
                            m_logger->error(_FNC_LOG_ "Broadcast send error to {}: {}", session->get_remote_endpoint(), ex.what());
                        }
                    }
                }
            );
        }
    }
}


void TCPTransport::broadcast_session_message(const std::vector<uint8_t>& data, std::shared_ptr<TCPSession> session)
{
    std::lock_guard<std::mutex> lock(m_sessions_mutex);
    
    if (m_sessions.empty()) {
        m_logger->debug(_FNC_LOG_ "No clients to broadcast to");
        return;
    }
    
    m_logger->info(_FNC_LOG_ "Broadcasting {} bytes to {} clients", 
                  __FUNCTION__, data.size(), m_sessions.size());
    
    // Send to all connected sessions
    for (auto& session_ : m_sessions) {
        if (session == session_)
        {
            continue;
        }
        
        if (session_->is_connected()) {
            // Send asynchronously (fire and forget)
            asio::co_spawn(
                m_io_context,
                session_->write_raw_data(data),
                [this, session_](std::exception_ptr e) {
                    if (e) {
                        try {
                            std::rethrow_exception(e);
                        }
                        catch (const std::exception& ex) {
                            m_logger->error(_FNC_LOG_ "Broadcast send error to {}: {}", 
                                         __FUNCTION__, session_->get_remote_endpoint(), ex.what());
                        }
                    }
                }
            );
        }
    }
}