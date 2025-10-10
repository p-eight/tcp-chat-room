#pragma once
#include "../common/asio/asio.hpp"
#include "../common/Interfaces/ILogger.hpp"
#include "../common/Interfaces/ISession.hpp"
#include "../common/Interfaces/ISessionInfo.hpp"
#include <memory>
#include <atomic>
#include <string>


class TCPTransport; // avoiding circular depedency

/* using enable_shared_from_this to allow a shared ownership using std::shared_ptr
*/
class TCPSession : public std::enable_shared_from_this<TCPSession>
{
public:
    TCPSession(asio::ip::tcp::socket socket, std::shared_ptr<ILogger> logger, std::weak_ptr<TCPTransport> transport);

    ~TCPSession();

    asio::awaitable<void> start();
    
    asio::awaitable<void> write_raw_data(const std::vector<uint8_t>& data);
    asio::awaitable<std::vector<uint8_t>> read_available_data();
    
    void close();

    std::string get_remote_endpoint() const;
    bool is_connected() const { return m_is_connected.load(); }

private:
    asio::ip::tcp::socket m_socket;
    std::shared_ptr<ILogger> m_logger;
    std::weak_ptr<TCPTransport> m_transport;
    std::atomic<bool> m_is_connected{true};
    std::array<uint8_t, 8192> m_raw_buffer;
    std::shared_ptr<TCPSession> m_self_keeper;
    std::shared_ptr<TCPTransport> get_server() const;
};