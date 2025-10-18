#pragma once

#include <string>
#include "../common/Interfaces/ISession.hpp"
#include "../common/Interfaces/ISessionInfo.hpp"
#include "../common/Interfaces/ILogger.hpp"
#include "../common/Interfaces/ISessionEventHandler.hpp"
#include "../common/asio/asio.hpp"

#define _FNC_LOG_ "[" __FUNCTION__ "] "

class TCPClientSession : public ISession 
{
public:
    TCPClientSession(
        std::shared_ptr<IDataChannel> dataChannel,
        std::shared_ptr<ISessionInfo> sessionInfo,
        std::shared_ptr<IClientEventHandler> eventHandler,
        std::shared_ptr<ILogger> logger) : 
        m_dataChannel(std::move(dataChannel)), 
        m_sessionInfo(sessionInfo), 
        m_eventHandler(eventHandler), 
        m_logger(logger), 
        m_sessionId(std::to_string(generate_session_id())), 
        m_isActive(false)
    {
        m_logger->info(_FNC_LOG_ "Session created with ID : {}.", m_sessionId);
    }

    ~TCPClientSession() override
    {
        stop();
        m_logger->info(_FNC_LOG_ "Client session destroyed.");
    }
    
    void start() override
    { 
        if(m_isActive.exchange(true))
        {
            m_logger->error(_FNC_LOG_ "Session already started!");
        }
        else
        {
            m_logger->info(_FNC_LOG_ "Session started!");
        }
        read_loop();
    };

    void stop() override
    { 
        if(m_isActive.exchange(false))
        {
            m_logger->info(_FNC_LOG_ "Session stopping!");
            m_dataChannel->close();

        }
        else
        {
            m_logger->error(_FNC_LOG_ "Session already stopped!");
        }
    };
    std::string get_session_id() const override { return m_sessionId; }
    SessionType get_session_type() const override { return m_sessionInfo->get_session_type(); }
    bool is_active() const override { return m_isActive.load(); }
    std::shared_ptr<IDataChannel> get_data_channel() override { return m_dataChannel; };
    std::shared_ptr<ISessionInfo> get_session_info() override { return m_sessionInfo; };


private:
    const std::string m_sessionId;
    std::atomic<bool> m_isActive;
    std::shared_ptr<IDataChannel> m_dataChannel;
    std::shared_ptr<ISessionInfo> m_sessionInfo;
    std::shared_ptr<ILogger> m_logger;
    std::shared_ptr<IClientEventHandler> m_eventHandler;

    static std::atomic<int> s_next_id;

    // Helper that atomically increments and returns the next ID
    static int generate_session_id() {
        return s_next_id.fetch_add(1, std::memory_order_relaxed);
    }

    asio::awaitable<void>read_loop();
    
};

inline std::atomic<int> TCPClientSession::s_next_id{1};