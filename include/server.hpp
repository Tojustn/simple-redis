#pragma once

#include "database.hpp"
#include "tcp_listener.hpp"
#include "tcp_stream.hpp"

// handle multiple client sockets and listening sockets
class Server {
public:
  explicit Server(int port) noexcept;
  Server &operator=(const Server &server) = delete;
  Server(const Server &server) = delete;

  // return 0
  void run();

private:
  void handle_connection(TcpStream &, std::string &);
  Database db_;
  TcpListener listening_socket_;
  const int BUFFER_SIZE = 4096;
};
