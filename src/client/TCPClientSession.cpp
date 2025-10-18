#include "TCPClientSession.hpp"

asio::awaitable<void> TCPClientSession::read_loop()
{
    try
    {
        while (m_isActive.load() && m_dataChannel)
        {
            try
            {
                auto data = co_await m_dataChannel->read_data();

                if (!data.empty())
                {
                    m_logger->debug(_FNC_LOG_ "Received {} bytes on session {}", data.size(), m_sessionId);

                    if (m_sessionInfo)
                    {
                        m_sessionInfo->set_last_activity_time();
                    }

                    if (m_eventHandler)
                    {
                        m_eventHandler->on_server_message_received(data);
                        m_eventHandler->on_data_received(data, m_sessionId);
                    }
                }
            }
            catch (const asio::system_error& e)
            {
                if (e.code() == asio::error::eof || 
                        e.code() == asio::error::connection_reset ||
                        e.code() == asio::error::operation_aborted)
                {
                    m_logger->info(_FNC_LOG_ "Connection closed: {}", e.what());
                    break;
                }
                throw e;
            }
        }
    }
    catch (const std::exception& e)
    {
        m_logger->error(_FNC_LOG_ "Exception : {}", e.what());

        if (m_eventHandler)
        {
            m_eventHandler->on_session_error(e.what(), m_sessionId);
        }
    }
}
