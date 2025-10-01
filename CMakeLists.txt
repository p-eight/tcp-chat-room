# Root CMakeLists.txt for Client-Server Project
cmake_minimum_required(VERSION 3.16)

# vcpkg integration (should be set before project())
if(DEFINED ENV{VCPKG_ROOT} AND NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    set(CMAKE_TOOLCHAIN_FILE "$ENV{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake"
        CACHE STRING "")
    message(STATUS "Using vcpkg toolchain: ${CMAKE_TOOLCHAIN_FILE}")
elseif(DEFINED CMAKE_TOOLCHAIN_FILE)
    message(STATUS "Using custom toolchain: ${CMAKE_TOOLCHAIN_FILE}")
endif()

# Project definition
project(ClientServerProject 
    VERSION 1.0.0
    DESCRIPTION "Cross-platform Chatroom Application"
    LANGUAGES CXX
)

# Set C++ standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Windows-specific definitions (must be set early)
if(WIN32)
    # Define Windows version for Asio and other libraries
    # 0x0601 = Windows 7, 0x0A00 = Windows 10
    add_compile_definitions(
        _WIN32_WINNT=0x0A00  # Windows 10
        WIN32_LEAN_AND_MEAN  # Exclude rarely-used stuff from Windows headers
        NOMINMAX             # Prevent Windows.h from defining min/max macros
    )
    message(STATUS "Windows version definitions added: _WIN32_WINNT=0x0A00")
endif()

# Set default build type for single-config generators
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Choose the type of build." FORCE)
    set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS "Debug" "Release" "MinSizeRel" "RelWithDebInfo")
endif()

# Determine architecture
if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(ARCH_DIR "x64")
else()
    set(ARCH_DIR "x86")
endif()

# Set output directories with Arch/Config structure
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin/${ARCH_DIR})
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib/${ARCH_DIR})
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib/${ARCH_DIR})

# For multi-config generators (Visual Studio, Xcode)
foreach(OUTPUTCONFIG ${CMAKE_CONFIGURATION_TYPES})
    string(TOUPPER ${OUTPUTCONFIG} OUTPUTCONFIG_UPPER)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${OUTPUTCONFIG_UPPER} ${CMAKE_BINARY_DIR}/bin/${ARCH_DIR}/${OUTPUTCONFIG})
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_${OUTPUTCONFIG_UPPER} ${CMAKE_BINARY_DIR}/lib/${ARCH_DIR}/${OUTPUTCONFIG})
    set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY_${OUTPUTCONFIG_UPPER} ${CMAKE_BINARY_DIR}/lib/${ARCH_DIR}/${OUTPUTCONFIG})
endforeach()

# For single-config generators (Make, Ninja)
if(CMAKE_BUILD_TYPE)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin/${ARCH_DIR}/${CMAKE_BUILD_TYPE})
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib/${ARCH_DIR}/${CMAKE_BUILD_TYPE})
    set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib/${ARCH_DIR}/${CMAKE_BUILD_TYPE})
endif()

# Find required packages from vcpkg
find_package(fmt CONFIG REQUIRED)
find_package(spdlog CONFIG REQUIRED)

# Compiler-specific options
if(MSVC)
    # Visual Studio compiler options
    add_compile_options(/W4 /utf-8)
    
    # For multi-config generators, use generator expressions
    add_compile_options("$<$<CONFIG:Debug>:/Od;/Zi;/RTC1>")
    add_compile_options("$<$<CONFIG:Release>:/O2;/DNDEBUG>")
    
    # Add DEBUG definition for debug builds
    add_compile_definitions("$<$<CONFIG:Debug>:DEBUG>")
else()
    # GCC/Clang compiler options
    add_compile_options(-Wall -Wextra)
    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        add_compile_options(-g -O0)
        add_compile_definitions(DEBUG)
    else()
        add_compile_options(-O2)
        add_compile_definitions(NDEBUG)
    endif()
endif()

# Platform-specific libraries
if(WIN32)
    set(PLATFORM_LIBS ws2_32)
    message(STATUS "Building for Windows - linking ws2_32")
elseif(UNIX)
    set(PLATFORM_LIBS pthread)
    message(STATUS "Building for Unix/Linux - linking pthread")
endif()

# Add subdirectories
add_subdirectory(src)

# Print build information
message(STATUS "")
message(STATUS "=== Build Configuration ===")
message(STATUS "Project: ${PROJECT_NAME} v${PROJECT_VERSION}")
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "Architecture: ${ARCH_DIR}")
message(STATUS "C++ standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "Compiler: ${CMAKE_CXX_COMPILER_ID}")
message(STATUS "Platform libraries: ${PLATFORM_LIBS}")
message(STATUS "vcpkg integration: ${CMAKE_TOOLCHAIN_FILE}")
if(CMAKE_CONFIGURATION_TYPES)
    message(STATUS "Output directory: ${CMAKE_BINARY_DIR}/bin/${ARCH_DIR}/<CONFIG>")
else()
    message(STATUS "Output directory: ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}")
endif()
message(STATUS "===============================")
message(STATUS "")

# Custom targets
add_custom_target(rebuild
    COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target clean
    COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR}
    COMMENT "Rebuilding all targets"
)

# CPack configuration for packaging
set(CPACK_PACKAGE_NAME "${PROJECT_NAME}")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "${PROJECT_DESCRIPTION}")
set(CPACK_PACKAGE_VENDOR "Your Company")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")
set(CPACK_RESOURCE_FILE_README "${CMAKE_CURRENT_SOURCE_DIR}/README.md")

include(CPack) 