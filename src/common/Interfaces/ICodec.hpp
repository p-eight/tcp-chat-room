#include "../DTO/Message.hpp"

class ICodec {
public:
    virtual ~ICodec() = default;
    virtual std::vector<uint8_t> encode(const Message& message) = 0;
    virtual Message decode(const std::vector<uint8_t>& data) = 0;
};