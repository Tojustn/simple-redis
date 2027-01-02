#include "tcp_stream.hpp"

#include <cerrno>
#include <fcntl.h>
#include <stdexcept>
#include <sys/socket.h>
#include <utility>

TcpStream::TcpStream(UniqueFd client_fd) : client_fd_(std::move(client_fd)) {
  // Fetch current flags to set non blocking
  int flags = fcntl(client_fd_.get(), F_GETFL, 0);
  if (flags == -1) {
    throw std::runtime_error("failed to get socket flags");
  }
  if (fcntl(client_fd_.get(), F_SETFL, flags | O_NONBLOCK) == -1) {
    throw std::runtime_error("failed to set socket flags");
  }
}

ssize_t TcpStream::recv(char *buffer, size_t length) {
  while (true) {
    const ssize_t bytes = ::recv(client_fd_.get(), buffer, length, 0);
    // EINTR means a signal interrupted the call, so try again
    if (bytes != -1 || errno != EINTR) {
      return bytes;
    }
  }
}

ssize_t TcpStream::send(const void *message, size_t length) {
  while (true) {
    const ssize_t bytes = ::send(client_fd_.get(), message, length, MSG_NOSIGNAL);
    if (bytes != -1 || errno != EINTR) {
      return bytes;
    }
  }
}

int TcpStream::fd() { return client_fd_.get(); }
