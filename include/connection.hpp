#pragma once
#include "./tcp_stream.hpp"
#include <string>

// Holds data to resume a connection
struct Connection {
  TcpStream stream;
  std::string read_buffer;
  std::string write_buffer;
};