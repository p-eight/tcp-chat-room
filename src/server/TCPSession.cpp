#include "TCPSession.hpp"
#include "TCPTransport.hpp" // Include here to resolve forward declaration
#include <iostream>
#include <format>

#define _FNC_LOG_ "[{}] "

// ============================================================================
// TCPSession Implementation
// ============================================================================

TCPSession::TCPSession(asio::ip::tcp::socket socket, 
                       std::shared_ptr<ILogger> logger, 
                       std::weak_ptr<TCPTransport> transport)
    : m_socket(std::move(socket)), m_logger(logger), m_transport(transport) {
    m_logger->info(_FNC_LOG_ "Session created for {}", __FUNCTION__, get_remote_endpoint());
}

TCPSession::~TCPSession() {
    close();
    m_logger->info(_FNC_LOG_ "Session destroyed for {}", __FUNCTION__, get_remote_endpoint());
}

std::shared_ptr<TCPTransport> TCPSession::get_server() const {
    return m_transport.lock(); // Convert weak_ptr to shared_ptr (returns nullptr if expired)
}

asio::awaitable<void> TCPSession::start() {
    try {
        auto self = shared_from_this();
        m_logger->info(_FNC_LOG_ "Client session starting for {}", __FUNCTION__, get_remote_endpoint());
        
        // Safely notify server about new connection
        if (auto server = get_server()) {
            server->on_client_connected(self);
        } else {
            m_logger->error(_FNC_LOG_ "Server no longer exists, closing session", __FUNCTION__);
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
            auto message = co_await read_message();
            
            if (message.empty()) {
                m_logger->info(_FNC_LOG_ "Client {} disconnected", __FUNCTION__, get_remote_endpoint());
                break;
            }
            
            // Safely notify server about received message
            server->on_message_received(message, self);
            
            // Log received message
            std::string msg_str(message.begin(), message.end());
            m_logger->info(_FNC_LOG_ "Received from {}: {}", __FUNCTION__, get_remote_endpoint(), msg_str);
        }
    }
    catch (const std::exception& e) {
        m_logger->error(_FNC_LOG_ "Session error for {}: {}", __FUNCTION__, get_remote_endpoint(), e.what());
    }
    
    // Cleanup
    close();
    
    // Safely notify server about disconnection
    if (auto server = get_server()) {
        server->on_client_disconnected(shared_from_this());
    }
}

asio::awaitable<std::vector<uint8_t>> TCPSession::read_message() {
    try {
        // Read message length first (4 bytes, network byte order)
        std::array<uint8_t, 4> length_buffer;
        auto bytes_read = co_await asio::async_read(
            m_socket,
            asio::buffer(length_buffer),
            asio::use_awaitable
        );
        
        if (bytes_read != 4) {
            co_return std::vector<uint8_t>{};
        }
        
        // Convert length from network byte order (big-endian)
        uint32_t message_length = 
            (static_cast<uint32_t>(length_buffer[0]) << 24) |
            (static_cast<uint32_t>(length_buffer[1]) << 16) |
            (static_cast<uint32_t>(length_buffer[2]) << 8) |
            static_cast<uint32_t>(length_buffer[3]);
        
        // Validate message length (prevent memory attacks)
        if (message_length == 0 || message_length > 65536) { // Max 64KB
            m_logger->error(_FNC_LOG_ "Invalid message length: {}", __FUNCTION__, message_length);
            co_return std::vector<uint8_t>{};
        }
        
        // Read the actual message payload
        std::vector<uint8_t> message(message_length);
        bytes_read = co_await asio::async_read(
            m_socket,
            asio::buffer(message),
            asio::use_awaitable
        );
        
        if (bytes_read != message_length) {
            m_logger->error(_FNC_LOG_ "Incomplete message read. Expected: {}, Got: {}", 
                          __FUNCTION__, message_length, bytes_read);
            co_return std::vector<uint8_t>{};
        }
        
        co_return message;
    }
    catch (const std::exception& e) {
        m_logger->error(_FNC_LOG_ "Read error for {}: {}", __FUNCTION__, get_remote_endpoint(), e.what());
        co_return std::vector<uint8_t>{};
    }
}

asio::awaitable<void> TCPSession::write_message(const std::vector<uint8_t>& data) {
    try {
        // Send message length first (4 bytes, network byte order)
        uint32_t length = static_cast<uint32_t>(data.size());
        std::array<uint8_t, 4> length_buffer = {
            static_cast<uint8_t>((length >> 24) & 0xFF),
            static_cast<uint8_t>((length >> 16) & 0xFF),
            static_cast<uint8_t>((length >> 8) & 0xFF),
            static_cast<uint8_t>(length & 0xFF)
        };
        
        // Write length header
        co_await asio::async_write(
            m_socket,
            asio::buffer(length_buffer),
            asio::use_awaitable
        );
        
        // Write the actual message payload
        co_await asio::async_write(
            m_socket,
            asio::buffer(data),
            asio::use_awaitable
        );
        
        m_logger->debug(_FNC_LOG_ "Sent {} bytes to {}", __FUNCTION__, data.size(), get_remote_endpoint());
    }
    catch (const std::exception& e) {
        m_logger->error(_FNC_LOG_ "Write error for {}: {}", __FUNCTION__, get_remote_endpoint(), e.what());
        throw;
    }
}

asio::awaitable<void> TCPSession::send_message(const std::vector<uint8_t>& data) {
    if (!m_is_connected) {
        co_return;
    }
    
    co_await write_message(data);
}

void TCPSession::close() {
    if (m_is_connected.exchange(false)) {
        std::error_code ec;
        m_socket.close(ec);
        if (ec) {
            m_logger->error(_FNC_LOG_ "Error closing socket for {}: {}", __FUNCTION__, get_remote_endpoint(), ec.message());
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