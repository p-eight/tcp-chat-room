#pragma once  
#include "../common/Interfaces/ITransport.hpp"  
#include "../common/Interfaces/ILogger.hpp"  
#include "../common/asio/asio.hpp"  
#include <memory>
#include <vector>
#include <atomic>
#include <thread>
#include <queue>
#include <unordered_set>
#include "TCPSession.hpp"


class TCPTransport : public ITransport, public std::enable_shared_from_this<TCPTransport>
{  
public:  

    /* creating as singleton*/
    static std::shared_ptr<TCPTransport> instance()
    {// Use a helper struct to access private constructor
        struct MakeSharedEnabler : public TCPTransport {
            MakeSharedEnabler() : TCPTransport() {}
        };
        
        static std::shared_ptr<TCPTransport> instance = std::make_shared<MakeSharedEnabler>();
        return instance;
    };

    ~TCPTransport() override;  
    
    /*  server management */
    void configure(int port, std::shared_ptr<ILogger> logger);
    void start_server(); 
    void stop_server();
    bool is_running() const {return m_server_running;}
    size_t get_active_connections();

    /* ITransport implementation */
    void send(const std::vector<uint8_t>& data) override;  
    std::vector<uint8_t> receive() override;  
    void close() override;  

    /* callbacks used by TCPSession class */
    void on_raw_data_received(const std::vector<uint8_t>& message, std::shared_ptr<TCPSession> session);
    void on_client_connected(std::shared_ptr<TCPSession> session);
    void on_client_disconnected(std::shared_ptr<TCPSession> session);

    /* deleting other constructors */
    TCPTransport(const TCPTransport&) = delete;
    TCPTransport& operator=(const TCPTransport&) = delete;
    TCPTransport(TCPTransport&&) = delete;
    TCPTransport& operator=(TCPTransport&&) = delete;

protected:
    TCPTransport() : m_port(0), m_acceptor(m_io_context), m_logger(nullptr) {};
private:
    
    asio::ip::port_type m_port;
    std::shared_ptr<ILogger> m_logger;
    std::atomic<bool> m_server_running{ false };

    /* asio components */
    asio::io_context m_io_context;
    asio::ip::tcp::acceptor m_acceptor;
    std::unique_ptr<std::thread> m_server_thread;
    std::unique_ptr<asio::executor_work_guard<asio::io_context::executor_type>> m_work_guard;

    /* session management */
    std::unordered_set<std::shared_ptr<TCPSession>> m_sessions;
    std::mutex m_sessions_mutex;
    std::condition_variable m_sessions_cv;

    // Message queue for receive() method
    std::queue<std::vector<uint8_t>> m_received_messages;
    std::mutex m_messages_mutex;
    std::condition_variable m_messages_cv;

    /* Internal async methods */
    asio::awaitable<void> accept_connections();
    asio::awaitable<void> handle_client(asio::ip::tcp::socket socket);

    /* helper methods*/
    void configure_acceptor();
    void add_session(std::shared_ptr<TCPSession> session);
    void remove_session(std::shared_ptr<TCPSession> session);
    void broadcast_to_all(const std::vector<uint8_t>& data);
    void broadcast_session_message(const std::vector<uint8_t>& data, std::shared_ptr<TCPSession> session);
};
