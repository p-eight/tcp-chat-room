# Main source directory configuration

# Create common interface library for shared dependencies
add_library(common INTERFACE)

# Set include directories for common headers
target_include_directories(common INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/common
    ${CMAKE_CURRENT_SOURCE_DIR}/common/Interfaces
)

# Link vcpkg packages to common interface
target_link_libraries(common INTERFACE
    fmt::fmt
    spdlog::spdlog
)

# Set compiler definitions for libraries
target_compile_definitions(common INTERFACE
    ASIO_STANDALONE=1
    ASIO_NO_DEPRECATED=1
)

# Add subdirectories for executables
add_subdirectory(client)
add_subdirectory(server)

message(STATUS "Configured source directories:")
message(STATUS "  - client")
message(STATUS "  - server") 
message(STATUS "  - common (interface library with vcpkg dependencies)")
message(STATUS "  - fmt: linked via vcpkg")
message(STATUS "  - spdlog: linked via vcpkg")