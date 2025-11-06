#pragma once

#include "ISession.hpp"
#include "ISessionEventHandler.hpp"

#include <memory>
#include <string>
#include <vector>

class IClientPool
{
public:
    virtual ~IClientPool() = default;
    // session management
    virtual void add_session(std::shared_ptr<ISession> session) = 0;
    virtual void remove_session(const std::string& session_id) = 0;
    virtual void remove_session(std::shared_ptr<ISession> session) = 0;
    virtual std::shared_ptr<ISession> find_session(const std::string& session_id) const = 0;
    virtual std::vector<std::shared_ptr<ISession>> get_sessions() const = 0;
    virtual size_t size() const = 0;
    virtual void stop_all() = 0;
    // event handler to notify upper layers 
    virtual void set_event_handler(std::shared_ptr<IServerEventHandler> handler) = 0;
};