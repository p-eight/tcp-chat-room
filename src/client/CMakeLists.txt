# Client executable configuration

# Collect all client source files
file(GLOB_RECURSE CLIENT_SOURCES
    "*.cpp"
    "*.cxx"
    "*.cc"
)

file(GLOB_RECURSE CLIENT_HEADERS
    "*.h"
    "*.hpp"
    "*.hxx"
)

# Create client executable
add_executable(client ${CLIENT_SOURCES} ${CLIENT_HEADERS})

# Link with common utilities
target_link_libraries(client PRIVATE common)

# Link platform-specific libraries
target_link_libraries(client PRIVATE ${PLATFORM_LIBS})

# Set target properties
set_target_properties(client PROPERTIES
    OUTPUT_NAME "client"
    DEBUG_POSTFIX "_d"
)

# Include directories (if client has its own headers)
target_include_directories(client PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

# Compiler-specific options for this target
if(MSVC)
    target_compile_options(client PRIVATE /W4)
else()
    target_compile_options(client PRIVATE -Wall -Wextra)
endif()

# Custom properties
set_property(TARGET client PROPERTY FOLDER "Executables")

message(STATUS "Client executable configured:")
message(STATUS "  Sources: ${CLIENT_SOURCES}")
message(STATUS "  Output: ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/client${CMAKE_EXECUTABLE_SUFFIX}")