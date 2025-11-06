#pragma once
#include <vector>
#include "../asio/asio.hpp"

class IDataChannel
{
public:
    virtual ~IDataChannel() = default;
    virtual asio::awaitable<std::vector<uint8_t>> read_data() = 0;
    virtual asio::awaitable<void> write_data(const std::vector<uint8_t>& data) = 0;
    virtual asio::any_io_executor get_executor() = 0;
    virtual void close() = 0;
};