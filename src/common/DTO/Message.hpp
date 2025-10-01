#include <string>
#include <chrono>

struct Message
{
    std::string sender;
    std::string message;
    std::chrono::system_clock::time_point timestamp;
};