#include <string>
#include "ISessionInfo.hpp"
#include "IDataChannel.hpp"

enum class SessionType
{
    CLIENT,
    SERVER
};

class ISession
{
public:
    virtual ~ISession() = default;
    virtual void start() = 0;
    virtual void stop() = 0;
    virtual bool is_active() const = 0;

    virtual std::string get_session_id() const = 0;
    virtual SessionType get_session_type() const = 0;

    virtual std::shared_ptr<IDataChannel> get_data_channel() = 0;
    virtual std::shared_ptr<ISessionInfo> get_session_info() = 0;
};