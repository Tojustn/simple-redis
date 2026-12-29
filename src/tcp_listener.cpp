#include "tcp_listener.hpp"

#include <cerrno>
#include <sys/socket.h>
#include <system_error>

TcpListener::TcpListener(uint16_t port, uint32_t ip) {
  fd_ = UniqueFd(::socket(PF_INET, SOCK_STREAM, 0));
  if (!fd_.valid()) {
    throw std::system_error(errno, std::generic_category(), "socket");
  }

  int opt = 1;
  if (::setsockopt(fd_.get(), SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) == -1) {
    throw std::system_error(errno, std::generic_category(), "setsockopt");
  }

  sockaddr_in addr = makeSockAddress(port, ip);
  if (::bind(fd_.get(), reinterpret_cast<const sockaddr *>(&addr), sizeof(addr)) == -1) {
    throw std::system_error(errno, std::generic_category(), "bind");
  }

  if (::listen(fd_.get(), SOMAXCONN) == -1) {
    throw std::system_error(errno, std::generic_category(), "listen");
  }
}

TcpStream TcpListener::accept() const {
  while (true) {
    const int client_fd = ::accept(fd_.get(), nullptr, nullptr);
    if (client_fd != -1) {
      return TcpStream(UniqueFd(client_fd));
    }
    if (errno != EINTR) {
      throw std::system_error(errno, std::generic_category(), "accept");
    }
  }
}

int TcpListener::fd() const noexcept { return fd_.get(); }

sockaddr_in TcpListener::makeSockAddress(uint16_t port, uint32_t ip) {
  sockaddr_in sockAddress{};
  sockAddress.sin_family = AF_INET;
  sockAddress.sin_port = htons(port);
  sockAddress.sin_addr.s_addr = htonl(ip);
  return sockAddress;
}
