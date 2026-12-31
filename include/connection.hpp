#pragma once
#include <string>
#include "./tcp_stream.hpp"

// Holds data to resume a connection
struct Connection{
    TcpStream stream;
    std::string read_buffer;
};