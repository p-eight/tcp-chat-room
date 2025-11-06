#pragma once
#include "../common/Interfaces/ISessionEventHandler.hpp"
#include "../common/Interfaces/ILogger.hpp"
#include<memory>

#define _FNC_LOG_ "[" __FUNCTION__ "] "

class SessionEventHandler : public IServerEventHandler
{
public:
    SessionEventHandler(std::shared_ptr<ILogger> logger) : m_logger(logger)
    {
        m_logger->info(_FNC_LOG_ "Started");
    }

    ~SessionEventHandler()
    {
        m_logger->info(_FNC_LOG_ "ended");
    }

    void on_client_connected(const std::string& client_id) override {    m_logger->info(_FNC_LOG_ "New client connected : {}", client_id); };
    void on_client_disconnected(const std::string& client_id) override { m_logger->info(_FNC_LOG_ "Client disconnected  : {}", client_id); };
    void on_client_message_received(const std::vector<uint8_t>& data, const std::string& client_id) override 
    {
        m_logger->info(_FNC_LOG_ "Received {} bytes from client {}", data.size(), client_id);
    };

    void on_session_started(const std::string& session_id) override { m_logger->info(_FNC_LOG_ "Session started : {}", session_id); };
    void on_session_stopped(const std::string& session_id) override { m_logger->info(_FNC_LOG_ "Session stopped : {}", session_id); };
    void on_data_received(const std::vector<uint8_t>& data, const std::string& session_id) override { m_logger->info(_FNC_LOG_ "Received {} bytes from session {}", data.size(), session_id); };
    void on_session_error(const std::string& error, const std::string& session_id) override { m_logger->error(_FNC_LOG_ "Session : {}. Error : {}", session_id, error); };
private:
    std::shared_ptr<ILogger> m_logger;
};