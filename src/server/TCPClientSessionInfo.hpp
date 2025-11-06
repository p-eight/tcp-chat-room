#include "../common/Interfaces/ISessionInfo.hpp"
#include "../common/Interfaces/ILogger.hpp"

#define _FNC_LOG_ "[" __FUNCTION__ "] "

class TCPClientSessionInfo : public ISessionInfo
{
public:
    TCPClientSessionInfo(asio::ip::tcp::socket& socket, std::shared_ptr<ILogger> logger, std::string id) : m_logger(logger), m_connection_time(std::chrono::system_clock::now()), m_session_id(std::move(id))
    {
        set_last_activity_time();
        m_local_endpoint = socket.local_endpoint().address().to_string();
        m_remote_endpoint = socket.remote_endpoint().address().to_string();

        m_logger->info(_FNC_LOG_ "TCPClientSessionInfo created for {} at {}", m_remote_endpoint, m_local_endpoint);
    };
    
    std::string get_remote_endpoint() const override { return m_remote_endpoint; };
    std::string get_local_endpoint() const  override { return m_local_endpoint; };
    std::chrono::system_clock::time_point get_last_activity_time() const override { return m_last_activity_time; };
    void set_last_activity_time() override { m_last_activity_time = std::chrono::system_clock::now(); }
    std::chrono::system_clock::time_point get_connection_time() const override { return m_connection_time; };
    // Client-specific info
    SessionType get_session_type() const override { return SessionType::CLIENT; };

private:
    const std::string m_session_id;
    std::shared_ptr<ILogger> m_logger;
    std::string m_remote_endpoint;
    std::string m_local_endpoint;

    std::chrono::system_clock::time_point m_last_activity_time;
    std::chrono::system_clock::time_point m_connection_time;
};