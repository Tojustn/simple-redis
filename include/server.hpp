#pragma once

#include "database.hpp"
#include "tcp_listener.hpp"
#include "tcp_stream.hpp"

// handle multiple client sockets and listening sockets
class Server {
public:
  explicit Server(int port);
  Server &operator=(const Server &server) = delete;
  Server(const Server &server) = delete;

  // return 0
  void run();

private:
  void handle_connection(TcpStream &, std::string &);
  // returns false if the client is gone
  bool send_all(TcpStream &, const char *data, size_t total_bytes);
  Database db_;
  TcpListener listening_socket_;
  static constexpr int BUFFER_SIZE = 4096;
};
