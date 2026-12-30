cmake_minimum_required(VERSION 3.20)

project(simple_redis LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(ENABLE_SANITIZERS "Enable ASan and UBSan" OFF)
option(ENABLE_MSAN "Enable MemorySanitizer (Linux with Clang only)" OFF)

if(ENABLE_MSAN)
  if(ENABLE_SANITIZERS)
    message(FATAL_ERROR "ENABLE_MSAN cannot be combined with ENABLE_SANITIZERS")
  endif()
  if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux" OR NOT CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    message(FATAL_ERROR "ENABLE_MSAN needs Linux and Clang")
  endif()
  # Set globally so Catch2 is built with it too
  add_compile_options(-fsanitize=memory -fsanitize-memory-track-origins -fno-omit-frame-pointer)
  add_link_options(-fsanitize=memory)
endif()

add_library(simple_redis_options INTERFACE)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang|AppleClang")
  target_compile_options(simple_redis_options INTERFACE -Wall -Wextra)
endif()

if(ENABLE_SANITIZERS)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang|AppleClang")
    target_compile_options(simple_redis_options INTERFACE
      -fsanitize=address,undefined
      -fno-omit-frame-pointer
    )
    target_link_options(simple_redis_options INTERFACE
      -fsanitize=address,undefined
    )
  endif()
endif()

add_library(simple_redis_lib STATIC
  src/database.cpp
  src/dispatcher.cpp
  src/protocol.cpp
  src/server.cpp
  src/tcp_listener.cpp
  src/tcp_stream.cpp
  src/unique_fd.cpp
)
target_include_directories(simple_redis_lib PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/include
  ${CMAKE_CURRENT_SOURCE_DIR}/src
)
target_link_libraries(simple_redis_lib PRIVATE simple_redis_options)

add_executable(simple_redis_server
  src/main.cpp
)
target_link_libraries(simple_redis_server PRIVATE
  simple_redis_lib
  simple_redis_options
)

include(CTest)
if(BUILD_TESTING)
  add_subdirectory(tests)
endif()
