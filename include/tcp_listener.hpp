#pragma once

#include "tcp_stream.hpp"
#include "unique_fd.hpp"
#include <cstdint>
#include <netinet/in.h>

class TcpListener {
public:
  explicit TcpListener(uint16_t port = 6379, uint32_t ip = INADDR_LOOPBACK);

  TcpStream accept() const;

  int fd() const noexcept;

private:
  static sockaddr_in makeSockAddress(uint16_t port, uint32_t ip);

  UniqueFd fd_;
};
