#pragma once  
#include <vector>
#include <memory>  
#include "ISession.hpp"
#include "ISessionEventHandler.hpp"  

// Base transport
class ITransport {
public:
    virtual ~ITransport() = default;
    virtual void start() = 0;
    virtual void stop() = 0;
    virtual bool is_running() const = 0;
};

// Client transport
class IClientTransport : public ITransport {
public:
    virtual asio::awaitable<void> connect(const std::string& host, int port) = 0;
    virtual asio::awaitable<void> disconnect() = 0;
    virtual bool is_connected() const = 0;
    virtual asio::awaitable<void> send_to_server(const std::vector<uint8_t>& data) = 0;
    virtual std::shared_ptr<ISession> get_server_session() = 0;
    virtual void set_event_handler(std::shared_ptr<IClientEventHandler> handler) = 0;
};

// Server transport
class IServerTransport : public ITransport {
public:
    virtual void configure(int port) = 0;
    virtual size_t get_active_connections() const = 0;
    virtual void broadcast_to_all(const std::vector<uint8_t>& data) = 0;
    virtual void broadcast_except_to(const std::vector<uint8_t>& data, const std::string& client_id) = 0;
    virtual bool send_to_client(const std::vector<uint8_t>& data, const std::string& client_id) = 0;
    virtual std::vector<std::shared_ptr<ISession>> get_client_sessions() = 0;
    virtual void set_event_handler(std::shared_ptr<IServerEventHandler> handler) = 0;
};