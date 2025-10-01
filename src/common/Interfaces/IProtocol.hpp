#include "ITransport.hpp"

class IProtocol
{
public:
    virtual ~IProtocol() = default;

    virtual void SendMessage(ITransport& transport, const std::vector<uint8_t>& data) = 0;
    virtual std::vector<uint8_t> ReceiveMessage(ITransport& transport) = 0;
    
};