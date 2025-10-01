#include <vector>

class ITransport
{
public:
    virtual ~ITransport() = default;

    virtual void send(const std::vector<uint8_t>& data) = 0;
    virtual std::vector<uint8_t> receive() = 0;
    virtual void close() = 0;
};