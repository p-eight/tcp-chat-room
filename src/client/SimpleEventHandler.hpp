#pragma once

#include "../common/Interfaces/ISessionEventHandler.hpp"
#include "../common/Interfaces/ILogger.hpp"

#define _FNC_LOG_ "[" __FUNCTION__ "] "

class SimpleEventHandler : public IClientEventHandler
{
public:
    SimpleEventHandler(std::shared_ptr<ILogger> logger) : m_logger(logger)
    {
        m_logger->info(_FNC_LOG_ "Created!");
    }

    ~SimpleEventHandler() override
    {
        m_logger->info(_FNC_LOG_ "Destroyed!");
    }
    
    // IClientEventHandler
    void on_connected_to_server() override 
    {
        m_logger->info(_FNC_LOG_ );
    };
    void on_disconnected_from_server() override 
    {
        m_logger->info(_FNC_LOG_ );
    };
    void on_server_message_received(const std::vector<uint8_t>& data) override 
    {
        m_logger->info(_FNC_LOG_ "Received {} bytes", data.size());
    };
    void on_connection_failed(const std::string& reason) override 
    {
        m_logger->error(_FNC_LOG_ "Reason : ", reason);
    };

    
    void on_session_started(const std::string& session_id) override 
    {
        m_logger->info(_FNC_LOG_ "Session ID : {}", session_id);
    };
    void on_session_stopped(const std::string& session_id) override 
    {
        m_logger->info(_FNC_LOG_ "Session ID : {}", session_id);
    };
    void on_data_received(const std::vector<uint8_t>& data, const std::string& session_id) override 
    {
        m_logger->info(_FNC_LOG_ "Received {} bytes from session : ", data.size(), session_id);
    };
    void on_session_error(const std::string& error, const std::string& session_id) override 
    {
        m_logger->error(_FNC_LOG_ "Error \'{}\' on session : {}", error, session_id);
    };
private:
    std::shared_ptr<ILogger> m_logger;
};