#pragma once
#include <string>
#include <vector>

class ISessionEventHandler 
{
public:
    virtual ~ISessionEventHandler() = default;
    virtual void on_session_started(const std::string& session_id) = 0;
    virtual void on_session_stopped(const std::string& session_id) = 0;
    virtual void on_data_received(const std::vector<uint8_t>& data, const std::string& session_id) = 0;
    virtual void on_session_error(const std::string& error, const std::string& session_id) = 0;
};

// Client-specific events
class IClientEventHandler : public ISessionEventHandler {
public:
    virtual void on_connected_to_server() = 0;
    virtual void on_disconnected_from_server() = 0;
    virtual void on_server_message_received(const std::vector<uint8_t>& data) = 0;
    virtual void on_connection_failed(const std::string& reason) = 0;
};

// Server-specific events  
class IServerEventHandler : public ISessionEventHandler {
public:
    virtual void on_client_connected(const std::string& client_id) = 0;
    virtual void on_client_disconnected(const std::string& client_id) = 0;
    virtual void on_client_message_received(const std::vector<uint8_t>& data, const std::string& client_id) = 0;
};