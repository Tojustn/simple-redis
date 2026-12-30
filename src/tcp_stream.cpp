#include "tcp_stream.hpp"

#include <cerrno>
#include <sys/socket.h>
#include <utility>

TcpStream::TcpStream(UniqueFd client_fd) noexcept : client_fd_(std::move(client_fd)) {}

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
