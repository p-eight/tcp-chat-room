#pragma once
#include "../common/Interfaces/IClientPool.hpp"
#include "../common/Interfaces/ILogger.hpp"
#include "../common/Interfaces/ISessionInfo.hpp"
#include "../common/Interfaces/IDataChannel.hpp"
#include "../common/Interfaces/ISessionPoolNotifier.hpp"
#include <memory>
#include <unordered_map>
#include <shared_mutex>

#define _FNC_LOG_ "[" __FUNCTION__ "] "
class TCPClientPool : public IClientPool, public ISessionPoolNotifier
{
public:
    TCPClientPool(std::shared_ptr<ILogger> logger) : m_logger(logger)
    {
        m_logger->info(_FNC_LOG_ "Created");
    }

    void add_session(std::shared_ptr<ISession> session) override 
    {
        if(!session)
        {
            m_logger->info(_FNC_LOG_ "Invalid shared_ptr");
            return;
        }
        m_logger->info(_FNC_LOG_ "Adding session");

        const auto id = session->get_session_id();
        // test if key already exists
        {
            std::shared_lock<std::shared_mutex> guard(m_mutex);
            if (m_sessions.count(id) > 0)
            {
                m_logger->info(_FNC_LOG_ "Session \'{}\' already exists on pool.", id);
                return;
            }
        }
        // add key
        {
            std::unique_lock<std::shared_mutex> guard(m_mutex);
            m_sessions[id] = session;
        }
        m_logger->info(_FNC_LOG_ "Session \'{}\' added.", id);

        if(auto h = m_handler.lock())
        {
            h->on_client_connected(id);
        }        
    };

    void remove_session(const std::string& session_id) override 
    {
        std::string msession_id = session_id;
        std::shared_ptr<ISession> toRemove;
        //find session
        {
            std::unique_lock<std::shared_mutex>(m_mutex);
            if(auto it = m_sessions.find(msession_id); m_sessions.end() != it)
            {
                toRemove = it->second;
                m_sessions.erase(it);
            }
            else
            {
                m_logger->error(_FNC_LOG_ "Session \'{}\' not found", msession_id);
                return;
            }
        }
        
        try
        {
            toRemove->stop();
            toRemove.reset();
            m_logger->info(_FNC_LOG_ "Session \'{}\' removed", msession_id);
        }
        catch (const std::exception& e)
        {
            m_logger->error(_FNC_LOG_ "Stopping session \'{}\' throw an exception : {}", msession_id, e.what());
        }

        if (auto h = m_handler.lock())
        {
            h->on_client_disconnected(msession_id);
        }
    };

    void remove_session(std::shared_ptr<ISession> session) override 
    {
        if(!session)
        {
            m_logger->error(_FNC_LOG_ "Invalid shared_ptr");
            return;
        }
        
        remove_session(session->get_session_id());
    };

    std::shared_ptr<ISession> find_session(const std::string& session_id) const override 
    { 
        m_logger->info(_FNC_LOG_); 
        
        if(auto session = m_sessions.find(session_id); session != m_sessions.end())
        {
            return session->second;
        }
        
        return nullptr; 
    };
    std::vector<std::shared_ptr<ISession>> get_sessions() const override 
    {
        m_logger->info(_FNC_LOG_); 
        auto sessions = std::vector<std::shared_ptr<ISession>>();
        {
            std::shared_lock lock(m_mutex);
            for (const auto& [id, session] : m_sessions) {
                sessions.push_back(session);
            }
        }
        return sessions; 
    };
    size_t size() const override { m_logger->info(_FNC_LOG_); return m_sessions.size(); };
    void stop_all() override {m_logger->info(_FNC_LOG_);};

    void set_event_handler(std::shared_ptr<IServerEventHandler> handler)
    {
        m_handler = handler;
        m_logger->info(_FNC_LOG_ "EventHandler set");
    }

    void on_session_data(const std::string& session_id, const std::vector<uint8_t>& data) override
    {
        m_logger->info(_FNC_LOG_ "Data received for session: " + session_id);
        if (auto handler = m_handler.lock()) 
        {
            handler->on_data_received(data, session_id);
        }
    }

    void on_session_disconnected(const std::string& session_id)  override
    {
        m_logger->info(_FNC_LOG_ "Session disconnected: " + session_id);
        if (auto handler = m_handler.lock()) {
            handler->on_client_disconnected(session_id);
        }
        remove_session(session_id);
    }

private:
    std::shared_ptr<ILogger> m_logger;
    std::unordered_map<std::string, std::shared_ptr<ISession>> m_sessions;
    mutable std::shared_mutex m_mutex;
    std::weak_ptr<IServerEventHandler> m_handler;
};
