#include "TCPClientTransport.hpp"
#include "TCPClientSession.hpp"
#include "TCPClientSessionInfo.hpp"
#include "../common/TCPDataChannel.hpp"

asio::awaitable<void> TCPClientTransport::connect(const std::string& host, int port)
{
    if (!m_clientEventHandler)
    {
        m_logger->error(_FNC_LOG_ "Event Handler not set!");
    }

    if (m_isConnected.load())
    {
        m_logger->error(_FNC_LOG_ "Already connected");
        co_return;
    }

    try
    {
        m_logger->info(_FNC_LOG_ "Connecting to {}:{}", host, port);

        // Resolve hostname
        asio::ip::tcp::resolver resolver(m_io_context);
        auto endpoints = co_await resolver.async_resolve(
            host,
            std::to_string(port),
            asio::use_awaitable
        );

        // Connect to server
        co_await asio::async_connect(
            m_socket,
            endpoints,
            asio::use_awaitable
        );

        m_isConnected.store(true);
        m_logger->info(_FNC_LOG_ "Connected to {}:{}", host, port);

        // Create session components
        auto session_info = std::make_shared<TCPClientSessionInfo>(m_socket, m_logger);
        auto data_channel = std::make_shared<TCPDataChannel>(std::move(m_socket), m_logger);


        m_serverSession = std::make_shared<TCPClientSession>(data_channel, session_info, m_clientEventHandler, m_logger);

        // Start the session
        m_serverSession->start();

        // Notify event handler
        if (m_clientEventHandler)
        {
            m_clientEventHandler->on_connected_to_server();
        }
    }
    catch (const std::exception& e)
    {
        m_isConnected.store(false);
        m_logger->error(_FNC_LOG_ "Connection failed: {}", e.what());

        if (m_clientEventHandler)
        {
            m_clientEventHandler->on_connection_failed(e.what());
        }
    }
}

asio::awaitable<void> TCPClientTransport::disconnect()
{
    if (!m_isConnected.load())
    {
        co_return; // Already disconnected
    }

    m_logger->info(_FNC_LOG_ "Disconnecting from server");

    {
        std::unique_lock<std::mutex> lock(m_sendMutex);
        if (m_activeSends.load(std::memory_order_relaxed) > 0)
        {
            m_logger->info(_FNC_LOG_ "Waiting for {} send operations to finish...", m_activeSends.load());
            m_sendCv.wait(lock, [this]() { return m_activeSends.load() == 0; });
        }
    }

    try
    {
        // Stop session
        if (m_serverSession)
        {
            m_serverSession->stop();
            m_serverSession.reset();
        }

        // Close socket if still open
        if (m_socket.is_open())
        {
            asio::error_code ec;
            m_socket.close(ec);
            if (ec)
            {
                m_logger->error(_FNC_LOG_ "Socket close warning: {}", ec.message());
            }
        }

        m_logger->info(_FNC_LOG_ "Disconnected from server");

        // Notify event handler
        if (m_clientEventHandler)
        {
            m_clientEventHandler->on_disconnected_from_server();
        }

        m_isConnected.store(false);
        m_sendCv.notify_all();
    }
    catch (const std::exception& e)
    {
        m_logger->error(_FNC_LOG_ "Error during disconnect: {}", e.what());
    }
}

asio::awaitable<void> TCPClientTransport::send_to_server(const std::vector<uint8_t>& data)
{
    if (!is_connected())
    {
        m_logger->error(_FNC_LOG_ "Not connected to server");
        co_return;
    }

    m_activeSends.fetch_add(1, std::memory_order_relaxed);

    try
    {
        if (auto dataChannel = m_serverSession->get_data_channel(); dataChannel)
        {
            m_logger->debug(_FNC_LOG_ "Sending {} bytes", data.size());

            co_await dataChannel->write_data(data);

            if (auto sessionInfo = m_serverSession->get_session_info(); sessionInfo)
            {
                sessionInfo->set_last_activity_time();
            }
        }
        else
        {
            m_logger->error(_FNC_LOG_ "Data channel not available.");
        }
    }
    catch (const std::exception& e)
    {
        m_logger->error(_FNC_LOG_ "Exception : {}", e.what());
    }

    m_activeSends.fetch_sub(1, std::memory_order_relaxed);
    m_sendCv.notify_all();
}
