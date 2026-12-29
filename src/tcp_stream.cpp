#include "tcp_stream.hpp"

#include <sys/socket.h>
#include <utility>

TcpStream::TcpStream(UniqueFd client_fd) noexcept : client_fd_(std::move(client_fd)) {}

ssize_t TcpStream::recv(char *buffer, size_t length) {
  return ::recv(client_fd_.get(), buffer, length, 0);
}

ssize_t TcpStream::send(const void *message, size_t length) {
  return ::send(client_fd_.get(), message, length, MSG_NOSIGNAL);
}

int TcpStream::fd() { return client_fd_.get(); }
