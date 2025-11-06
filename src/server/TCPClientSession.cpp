#include "TCPClientSession.hpp"

void TCPClientSession::start()
{
    m_logger->info(_FNC_LOG_ "Starting session : {}", m_sessionId);
    m_isActive.exchange(true);
    asio::co_spawn(m_dataChannel->get_executor(), readLoop(), asio::detached);
}
void TCPClientSession::stop()
{
    if (!m_isActive.exchange(false))
    {
        return;
    }
    m_logger->info(_FNC_LOG_ "Stopping session : {}", m_sessionId);
    m_dataChannel->close();

    if (auto notifier = m_sessionPoolNotifier.lock())
    {
        notifier->on_session_disconnected(m_sessionId);
    }
}

asio::awaitable<void> TCPClientSession::readLoop()
{
    while (m_isActive.load())
    {
        auto data = co_await m_dataChannel->read_data();
        
        if (data.size() == 0)
        {
            m_logger->trace(_FNC_LOG_ "Session {} closed its data channel", m_sessionId);
            break;
        }
        m_logger->trace(_FNC_LOG_ "Session {} received {} bytes", m_sessionId, data.size());

        if (auto notifier = m_sessionPoolNotifier.lock())
        {
            notifier->on_session_data(m_sessionId, data);
        }
    }
    m_logger->info(_FNC_LOG_ "stopped loop");
    stop();
}
