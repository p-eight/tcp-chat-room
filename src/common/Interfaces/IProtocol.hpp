#include "../asio/asio.hpp"
#include "ITransport.hpp"
#include "IDataChannel.hpp"

class IProtocol {
public:
    virtual ~IProtocol() = default;
    virtual asio::awaitable<void> send_message(
        std::shared_ptr<IDataChannel> channel, 
        const std::vector<uint8_t>& data
    ) = 0;
    virtual asio::awaitable<std::vector<uint8_t>> receive_message(
        std::shared_ptr<IDataChannel> channel
    ) = 0;
    virtual std::string get_protocol_name() const = 0;
    virtual uint32_t get_protocol_version() const = 0;
};