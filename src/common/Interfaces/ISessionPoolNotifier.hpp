#pragma once
#include <string>
#include <vector>

class ISessionPoolNotifier
{
public:
    virtual ~ISessionPoolNotifier() = default;
    // events that will be called from sessions to send notifications to pool
    virtual void on_session_data(const std::string& session_id, const std::vector<uint8_t>& data) =0;
    virtual void on_session_disconnected(const std::string& session_id) = 0;
};