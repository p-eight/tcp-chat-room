#include <iostream>
#include "spdlogger.hpp"

int main(int argc, char *argv[])
{
    std::shared_ptr<ILogger> logger = std::make_shared<spdlogger>();

    logger->info("Hello, World! >> Server here");
    logger->info("Logger initialized successfully");
    logger->info("[{}] -> [{}]", argc, argv[0]);
}