#include "protocol.hpp"
#include <array>
#include <cerrno>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <system_error>
#include <unistd.h>

// RAII wrapper around a socket
class Socket {
public:
  Socket() {
    //  int socket(int domain, int type, int protocol);
    fd_ = socket(PF_INET, SOCK_STREAM, 0);

    if (fd_ == -1) {
      throw std::system_error(errno, std::generic_category(), "socket");
    }
    sockaddr_in addr = makeSockAddress(6379);
    auto res = ::bind(fd_, reinterpret_cast<const sockaddr *>(&addr), sizeof(addr));

    if (res == -1) {
      const int err = errno; // save it before close can change it
      close(fd_);
      throw std::system_error(err, std::generic_category(), "bind");
    }

    res = ::listen(fd_, SOMAXCONN);

    if (res == -1) {
      const int err = errno;
      close(fd_);
      throw std::system_error(err, std::generic_category(), "listen");
    }
    // accepts the next connection from listen queue, the two nullptrs are if we wantot knwo teh
    // sockaddr and length
    const int client_fd = ::accept(fd_, nullptr, nullptr);

    if (client_fd == -1) {
      const int err = errno;
      close(fd_);
      throw std::system_error(err, std::generic_category(), "accept");
    }

    std::array<char, BUFFER_SIZE> recv_buf{};
    std::string client_buf;
    size_t current_idx = 0;

    while (true) {
      const ssize_t receive_res = ::recv(client_fd, recv_buf.data(), recv_buf.size(), 0);

      if (receive_res == 0) {
        break;
      } else if (receive_res == -1) {
        // Means error, check for an interrupt EINTR else throw
        const int err = errno;
        if (err != EINTR) {
          break;
        }
        continue;
      }

      client_buf.append(recv_buf.data(), static_cast<size_t>(receive_res));

      std::string_view current_message{client_buf.data() + current_idx,
                                       client_buf.size() - current_idx};
      DecodeResponse response = decode(current_message);
      switch (response.status) {
      case DecodeStatus::OK:
        dispatch();
      case DecodeStatus::NEED_MORE:
        continue;
      case DecodeStatus::BAD_INPUT:
        break;
      }
    }
    std::cout << "connected" << std::endl;
    close(client_fd); // temporary, until you add the recv loop
  }

  ~Socket() {

    if (fd_ != -1) {
      // Closes any file descriptor6
      close(fd_);
    }
  }

private:
  // defaults to local ip address
  sockaddr_in makeSockAddress(uint16_t port, uint32_t ip = INADDR_LOOPBACK) {
    sockaddr_in sockAddress = sockaddr_in();
    sockAddress.sin_family = AF_INET;
    sockAddress.sin_port = htons(port);
    sockAddress.sin_addr.s_addr = htonl(ip);

    return sockAddress;
  }
  const int BUFFER_SIZE = 4096;
  int fd_;
};
