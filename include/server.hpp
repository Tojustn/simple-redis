#pragma once
#include <unordered_map>

#include "database.hpp"
#include "tcp_listener.hpp"
#include "tcp_stream.hpp"
#include "connection.hpp"

// handle multiple client sockets and listening sockets
class Server {
public:
  explicit Server(int port);
  Server &operator=(const Server &server) = delete;
  Server(const Server &server) = delete;

  // return 0
  void run();

private:
  // reads and runs commands, adding replies to write_buffer. never sends
  // returns false if the connection should be closed
  bool handle_read(Connection &);
  // sends as much of write_buffer as the socket will take
  // returns false if the client is gone
  bool handle_write(Connection &);
  Database db_;
  std::unordered_map<int, Connection> connections_;
  TcpListener listening_socket_;

  static constexpr int BUFFER_SIZE = 4096;
};
