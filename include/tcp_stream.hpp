#pragma once

#include "unique_fd.hpp"
#include <cstddef>
#include <sys/types.h>

class TcpStream {
public:
  explicit TcpStream(UniqueFd client_fd) noexcept;
  ssize_t recv(char *buffer, size_t length);
  ssize_t send(const void *message, size_t length);
  int fd();

private:
  UniqueFd client_fd_;
};
