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
  // returns false if the connection should be closed
  bool handle_connection(Connection &);
  // returns false if the client is gone
  bool send_all(TcpStream &, const char *data, size_t total_bytes);
  Database db_;
  std::unordered_map<int, Connection> connections_;
  TcpListener listening_socket_;

  static constexpr int BUFFER_SIZE = 4096;
};
