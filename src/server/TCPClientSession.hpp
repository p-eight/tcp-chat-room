#pragma once
#include "../common/asio/asio.hpp"
#include "../common/Interfaces/ILogger.hpp"
#include "../common/Interfaces/ISession.hpp"
#include "../common/Interfaces/ISessionInfo.hpp"
#include "../common/Interfaces/ISessionPoolNotifier.hpp"
#include <memory>
#include <atomic>
#include <string>

#define _FNC_LOG_ "[" __FUNCTION__ "] "

class TCPClientSession : public ISession
{
public:
    TCPClientSession(
        std::shared_ptr<IDataChannel> dataChannel,
        std::shared_ptr<ISessionInfo> sessionInfo,
        std::weak_ptr<ISessionPoolNotifier> sessionPoolNotifier,
        std::shared_ptr<ILogger> logger) : 
        m_dataChannel(std::move(dataChannel)), 
        m_sessionInfo(sessionInfo),
        m_sessionPoolNotifier(sessionPoolNotifier),
        m_logger(logger),
        m_sessionId(std::to_string(generate_session_id()))
    {
        m_logger->info(_FNC_LOG_ "Session created with ID : {}.", m_sessionId);
    }

    void start() override;
    void stop() override ;
    bool is_active() const override { m_logger->info(_FNC_LOG_); return m_isActive.load(); };
    std::string get_session_id() const override { m_logger->info(_FNC_LOG_); return m_sessionId; };
    SessionType get_session_type() const override { m_logger->info(_FNC_LOG_); return m_sessionInfo->get_session_type(); };
    std::shared_ptr<IDataChannel> get_data_channel() override {m_logger->info(_FNC_LOG_); return m_dataChannel;};
    std::shared_ptr<ISessionInfo> get_session_info() override {m_logger->info(_FNC_LOG_); return m_sessionInfo;};

private:
    const std::string m_sessionId;
    std::shared_ptr<IDataChannel> m_dataChannel;
    std::shared_ptr<ISessionInfo> m_sessionInfo;
    std::shared_ptr<ILogger> m_logger;
    std::atomic<bool> m_isActive{false};
    std::weak_ptr<ISessionPoolNotifier> m_sessionPoolNotifier;

    asio::awaitable<void> readLoop();


    static std::atomic<int> s_next_id;
    // Helper that atomically increments and returns the next ID
    static int generate_session_id() {
        return s_next_id.fetch_add(1, std::memory_order_relaxed);
    }
};

inline std::atomic<int> TCPClientSession::s_next_id{1};