#include <string>
#include <chrono>
#include "ISession.hpp"

class ISessionInfo
{
public:
    virtual ~ISessionInfo() = default;
    virtual std::string get_remote_endpoint() const = 0;
    virtual std::string get_local_endpoint() const = 0;
    virtual std::chrono::system_clock::time_point get_last_activity_time() const = 0;
    virtual std::chrono::system_clock::time_point get_connection_time() const = 0;
    // Client-specific info
    virtual SessionType get_session_type() const = 0;
};