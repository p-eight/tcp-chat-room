# Main source directory configuration

# Add common utilities as interface library
add_library(common INTERFACE)

# Set include directories for common headers
target_include_directories(common INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/common
)

# If common had source files, we would use:
# add_library(common STATIC)
# target_sources(common PRIVATE common/utilities.cpp)
# target_include_directories(common PUBLIC common)

# Add subdirectories for executables
add_subdirectory(client)
add_subdirectory(server)

# Optional: Add common subdirectory if it has its own CMakeLists.txt
# add_subdirectory(common)

message(STATUS "Configured source directories:")
message(STATUS "  - client")
message(STATUS "  - server") 
message(STATUS "  - common (interface library)")