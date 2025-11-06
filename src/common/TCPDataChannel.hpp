#pragma once
#include "Interfaces/IDataChannel.hpp"
#include "Interfaces/ILogger.hpp"
#include <array>
#include <vector>
#include <memory>
#include "../asio/asio.hpp"

#define _FNC_LOG_ "[" __FUNCTION__ "] "


class TCPDataChannel : public IDataChannel, public std::enable_shared_from_this<TCPDataChannel>
{
public:
    TCPDataChannel(asio::ip::tcp::socket socket, std::shared_ptr<ILogger> logger) : m_socket(std::move(socket)), m_logger(logger), m_recv_buffer{ 0 }
    {
        if(!m_logger)
        {
            throw std::invalid_argument(_FNC_LOG_ "Logger cannot be null");
        }

        m_logger->info(_FNC_LOG_ "Data channel created");
    }

    ~TCPDataChannel()
    {
        close();
        m_logger->info(_FNC_LOG_ "Data channel destroyed.");
    }

    void close() override
    {
        if (m_is_open.exchange(false))
        {
            std::error_code ec;
            m_socket.close(ec);
            if (ec)
            {
                m_logger->error(_FNC_LOG_ "Error closing socket : {}-{}", ec.value(), ec.message());
            }
        }
    }

    asio::awaitable<void> write_data(const std::vector<uint8_t>& data) override
    {
        try 
        {
            if (data.empty()) {
                co_return;
            }
            
            // copy data to ensure it will be available while we need it
            m_send_buffer = data;
            // Write raw data as-is (no protocol framing)
            co_await asio::async_write(m_socket, asio::buffer(m_send_buffer), asio::use_awaitable);
            
            m_logger->debug(_FNC_LOG_ "Wrote {} raw bytes", m_send_buffer.size());
        }
        catch (const std::exception& e) {
            m_logger->error(_FNC_LOG_ "Write error for : {}", e.what());
            throw;
        }
    }

    asio::awaitable<std::vector<uint8_t>> read_data() override
    {
        try 
        {
            auto bytes_read = co_await m_socket.async_read_some(
                asio::buffer(m_recv_buffer),
                asio::use_awaitable
            );

            if (bytes_read == 0)
            {
                co_return std::vector<uint8_t>{};
            }

            std::vector<uint8_t> result(m_recv_buffer.begin(), m_recv_buffer.begin() + bytes_read);

            m_logger->debug(_FNC_LOG_ "Read {} raw bytes", bytes_read);

            co_return result;
        }
        catch (const std::exception& e) {
            m_logger->error(_FNC_LOG_ "Read error for : {}", e.what());
            co_return std::vector<uint8_t>{};
        }
            
    }

    asio::any_io_executor get_executor() override 
    {
        return m_socket.get_executor();
    }

private:
    asio::ip::tcp::socket m_socket;
    std::array<uint8_t, 8192> m_recv_buffer;
    std::vector<uint8_t> m_send_buffer;
    std::shared_ptr<ILogger> m_logger;
    std::atomic<bool> m_is_open{true};
};