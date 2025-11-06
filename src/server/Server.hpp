#pragma once
#include <memory>
#include "../common/Interfaces/ITransport.hpp"
#include "../common/Interfaces/ILogger.hpp"
#include "../common/Interfaces/ISessionEventHandler.hpp"



class Server : public IServerEventHandler, public std::enable_shared_from_this<Server>
{
public:
    Server(std::unique_ptr<IServerTransport> server, std::shared_ptr<ILogger> logger) : m_server(std::move(server)), m_logger(logger)
    {

    }

    void run()
    {
        m_server->set_event_handler(shared_from_this());
        m_server->start();
    }

    void on_client_connected(const std::string& client_id) override {    m_logger->info(_FNC_LOG_ "New client connected : {}", client_id); };
    void on_client_disconnected(const std::string& client_id) override { m_logger->info(_FNC_LOG_ "Client disconnected  : {}", client_id); };
    void on_client_message_received(const std::vector<uint8_t>& data, const std::string& client_id) override 
    {
        m_logger->info(_FNC_LOG_ "Received {} bytes from client {}", data.size(), client_id);

        m_server->broadcast_except_to(data, client_id);        
    };

    void on_session_started(const std::string& session_id) override { m_logger->info(_FNC_LOG_ "Session started : {}", session_id); };
    void on_session_stopped(const std::string& session_id) override { m_logger->info(_FNC_LOG_ "Session stopped : {}", session_id); };
    void on_data_received(const std::vector<uint8_t>& data, const std::string& session_id) override
    {
        m_logger->info(_FNC_LOG_ "Received {} bytes from client {}", data.size(), session_id);

        m_server->broadcast_except_to(data, session_id);
    };
    void on_session_error(const std::string& error, const std::string& session_id) override { m_logger->error(_FNC_LOG_ "Session : {}. Error : {}", session_id, error); };

private:
    std::unique_ptr<IServerTransport> m_server;
    std::shared_ptr<ILogger> m_logger;

};