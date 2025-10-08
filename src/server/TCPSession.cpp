#include "TCPSession.hpp"
#include "TCPTransport.hpp" // Include here to resolve forward declaration
#include <iostream>
#include <format>

#define _FNC_LOG_ "[" __FUNCTION__ "] "

// ============================================================================
// TCPSession Implementation
// ============================================================================

TCPSession::TCPSession(asio::ip::tcp::socket socket, 
                       std::shared_ptr<ILogger> logger, 
                       std::weak_ptr<TCPTransport> transport)
    : m_socket(std::move(socket)), m_logger(logger), m_transport(transport) {
    m_logger->info(_FNC_LOG_ "Session created for {}", get_remote_endpoint());
}

TCPSession::~TCPSession() {
    close();
    m_self_keeper.reset();  // Release self-reference
    m_logger->info(_FNC_LOG_ "Session destroyed for {}", get_remote_endpoint());
}

std::shared_ptr<TCPTransport> TCPSession::get_server() const {
    return m_transport.lock(); // Convert weak_ptr to shared_ptr (returns nullptr if expired)
}

asio::awaitable<void> TCPSession::start() {
    try {
        auto self = shared_from_this();
        m_self_keeper = self;  // Keep session alive during async operations
        m_logger->info(_FNC_LOG_ "Client session starting for {}", get_remote_endpoint());
        
        // Safely notify server about new connection
        if (auto server = get_server()) {
            server->on_client_connected(self);
        } else {
            m_logger->error(_FNC_LOG_ "Server no longer exists, closing session");
            co_return;
        }
        
        // Main session loop - continuously read messages
        while (m_is_connected) {
            // Check if server still exists
            auto server = get_server();
            if (!server) {
                m_logger->info(_FNC_LOG_ "Server destroyed, closing session for {}", 
                              __FUNCTION__, get_remote_endpoint());
                break;
            }
            
            // Read message from client
            auto raw_data = co_await read_available_data();
            
            if (raw_data.empty()) {
                m_logger->info(_FNC_LOG_ "Client {} disconnected", get_remote_endpoint());
                break;
            }
            
            // Safely notify server about received message
            server->on_raw_data_received(raw_data, self);
            
            // Log received message
            m_logger->info(_FNC_LOG_ "Received from {} raw data of {} bytes", get_remote_endpoint(), raw_data.size());
        }
    }
    catch (const std::exception& e) {
        m_logger->error(_FNC_LOG_ "Session error for {}: {}", get_remote_endpoint(), e.what());
    }
    
    // Cleanup
    close();
    
    // Safely notify server about disconnection
    if (auto server = get_server()) {
        server->on_client_disconnected(shared_from_this());
    }
}

asio::awaitable<std::vector<uint8_t>> TCPSession::read_available_data() {
    try 
    {
        auto bytes_read = co_await m_socket.async_read_some(
            asio::buffer(m_raw_buffer),
            asio::use_awaitable
        );

        if (bytes_read == 0)
        {
            co_return std::vector<uint8_t>{};
        }

        std::vector<uint8_t> result(m_raw_buffer.begin(), m_raw_buffer.begin() + bytes_read);

        m_logger->debug(_FNC_LOG_ "Read {} raw bytes from {}", bytes_read, get_remote_endpoint());

        co_return result;
    }
    catch (const std::exception& e) {
        m_logger->error(_FNC_LOG_ "Read error for {}: {}", get_remote_endpoint(), e.what());
        co_return std::vector<uint8_t>{};
    }
}

asio::awaitable<void> TCPSession::write_raw_data(const std::vector<uint8_t>& data) {
    try {
        if (data.empty()) {
            co_return;
        }

        std::vector<uint8_t> data_copy = data;
        // Write raw data as-is (no protocol framing)
        co_await asio::async_write(m_socket, asio::buffer(data_copy), asio::use_awaitable);
        
        m_logger->debug(_FNC_LOG_ "Wrote {} raw bytes to {}", data_copy.size(), get_remote_endpoint());
    }
    catch (const std::exception& e) {
        m_logger->error(_FNC_LOG_ "Write error for {}: {}", get_remote_endpoint(), e.what());
        throw;
    }
}

void TCPSession::close() {
    if (m_is_connected.exchange(false)) {
        std::error_code ec;
        m_socket.close(ec);
        if (ec) {
            m_logger->error(_FNC_LOG_ "Error closing socket for {}: {}", get_remote_endpoint(), ec.message());
        }
    }
}

std::string TCPSession::get_remote_endpoint() const {
    try {
        auto endpoint = m_socket.remote_endpoint();
        return std::format("{}:{}", endpoint.address().to_string(), endpoint.port());
    }
    catch (const std::exception&) {
        return "unknown";
    }
}