#include <string>
#include "../asio/asio.hpp"
#include "IDataChannel.hpp"
#include "ISessionEventHandler.hpp"
#include "ISession.hpp"

class IMessageProcessor 
{
public:
    virtual ~IMessageProcessor() = default;
    virtual asio::awaitable<void> process_messages(
        std::shared_ptr<IDataChannel> channel,
        std::shared_ptr<ISessionEventHandler> handler,
        const std::string& session_id,
        SessionType session_type = SessionType::SERVER  // Add context
    ) = 0;
};