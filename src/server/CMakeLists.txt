# Server executable configuration

# Collect all server source files
file(GLOB_RECURSE SERVER_SOURCES
    "*.cpp"
    "*.cxx"
    "*.cc"
)

file(GLOB_RECURSE SERVER_HEADERS
    "*.h"
    "*.hpp"
    "*.hxx"
)

# Create server executable
add_executable(server ${SERVER_SOURCES} ${SERVER_HEADERS})

# Link with common utilities
target_link_libraries(server PRIVATE common)

# Link platform-specific libraries
target_link_libraries(server PRIVATE ${PLATFORM_LIBS})

# Set target properties (remove debug postfix)
set_target_properties(server PROPERTIES
    OUTPUT_NAME "server"
    DEBUG_POSTFIX ""
)

# Include directories (if server has its own headers)
target_include_directories(server PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

# Compiler-specific options for this target
if(MSVC)
    target_compile_options(server PRIVATE /W4)
else()
    target_compile_options(server PRIVATE -Wall -Wextra)
endif()

# Custom properties
set_property(TARGET server PROPERTY FOLDER "Executables")

message(STATUS "Server executable configured:")
message(STATUS "  Sources: ${SERVER_SOURCES}")