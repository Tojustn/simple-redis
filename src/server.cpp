#include "server.hpp"

#include "dispatcher.hpp"
#include "protocol.hpp"
#include "tcp_stream.hpp"
#include <cerrno>
#include <poll.h>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

namespace {
constexpr const char *PROTOCOL_ERROR = "Protocol error";
}
Server::Server(int port) : db_(), connections_(), listening_socket_(port) {}

void Server::run() {
  std::vector<pollfd> fds;
  fds.reserve(8);
  while (true) {
    fds.clear();
    fds.push_back({listening_socket_.fd(), POLLIN, 0});
    for (const auto &[fd, connection] : connections_) {
      short events = POLLIN;
      // only ask about room to send when there is something left to send
      if (!connection.write_buffer.empty()) {
        events |= POLLOUT;
      }
      fds.push_back({fd, events, 0});
    }

    // sleeps until at least one socket is ready, then fills in each revents
    if (::poll(fds.data(), fds.size(), -1) == -1) {
      if (errno == EINTR)
        continue;
      throw std::system_error(errno, std::generic_category(), "poll");
    }

    for (const pollfd &p : fds) {
      if (p.revents == 0)
        continue;

      if (p.fd == listening_socket_.fd()) {
        if (!(p.revents & POLLIN))
          throw std::runtime_error("listening socket failed");
        TcpStream stream = listening_socket_.accept();
        const int client_fd = stream.fd();
        connections_.emplace(client_fd, Connection{std::move(stream), {}, {}});
        continue;
      }

      Connection &connection = connections_.at(p.fd);
      bool keep = true;

      // read before checking for a hang up, so a client's last command isn't lost
      if (p.revents & POLLIN) {
        keep = handle_read(connection);
      } else if (p.revents & (POLLHUP | POLLERR)) {
        keep = false;
      }

      // send replies now, even if we're about to close, so an error reply gets out
      if (!connection.write_buffer.empty() && !handle_write(connection)) {
        keep = false;
      }

      if (!keep)
        connections_.erase(p.fd); // also closes the socket
    }
  }
}

bool Server::handle_read(Connection &connection) {
  char temp_buffer[BUFFER_SIZE];
  const ssize_t byte_count = connection.stream.recv(temp_buffer, BUFFER_SIZE);
  if (byte_count == -1 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
    return true;
  }
  if (byte_count <= 0)
    return false;

  connection.read_buffer.append(temp_buffer, static_cast<size_t>(byte_count));
  while (true) {
    const DecodeResponse decode_response = decode(std::string_view(connection.read_buffer));

    switch (decode_response.status) {
    case DecodeStatus::BAD_INPUT: {
      connection.write_buffer += encode(Reply{ReplyStatus::Error, PROTOCOL_ERROR});
      return false;
    }
    case DecodeStatus::NEED_MORE:
      return true;
    case DecodeStatus::OK: {
      connection.read_buffer.erase(0, decode_response.bytes_consumed);
      Reply dispatch_status = dispatch(db_, decode_response.args);
      connection.write_buffer += encode(dispatch_status);
      break;
    }
    }
  }
}

bool Server::handle_write(Connection &connection) {
  size_t total_sent = 0;
  while (total_sent < connection.write_buffer.size()) {
    const ssize_t bytes_sent = connection.stream.send(connection.write_buffer.data() + total_sent,
                                                      connection.write_buffer.size() - total_sent);
    // socket is full, the rest goes out later
    if (bytes_sent == -1 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
      break;
    }
    if (bytes_sent <= 0) {
      return false;
    }
    total_sent += static_cast<size_t>(bytes_sent);
  }
  connection.write_buffer.erase(0, total_sent);
  return true;
}
