#include "server.hpp"

#include "dispatcher.hpp"
#include "protocol.hpp"
#include "tcp_stream.hpp"
#include <string>
#include <string_view>

namespace{
  constexpr const char* PROTOCOL_ERROR = "Protocol error";
}
Server::Server(int port): db_(), listening_socket_(port) {}

void Server::run() {
  std::string read_buffer{};
  read_buffer.reserve(BUFFER_SIZE);
  while (true) {
    TcpStream stream = listening_socket_.accept();
    handle_connection(stream, read_buffer);
    read_buffer.clear();
  }
}
void Server::handle_connection(TcpStream &stream, std::string &read_buffer) {
  read_buffer.clear();
  char temp_buffer[BUFFER_SIZE];

  while (true) {
    ssize_t byte_count = stream.recv(temp_buffer, BUFFER_SIZE);
    if (byte_count <= 0)
      return;

    read_buffer.append(temp_buffer, static_cast<size_t>(byte_count));
    bool needs_more = false;
    while (!needs_more) {
      const DecodeResponse decode_response = decode(std::string_view(read_buffer));

      switch (decode_response.status) {
      case DecodeStatus::BAD_INPUT: {
        std::string reply_string = encode(Reply{ReplyStatus::Error, PROTOCOL_ERROR});
        send_all(stream, reply_string.data(), reply_string.size());
        return;
      }
      case DecodeStatus::NEED_MORE:
        needs_more = true;
        break;
      case DecodeStatus::OK: {
        read_buffer.erase(0, decode_response.bytes_consumed);
        Reply dispatch_status = dispatch(db_, decode_response.args);
        std::string reply_string = encode(dispatch_status);
        if (!send_all(stream, reply_string.data(), reply_string.size()))
          return;
        break;
      }
      }
    }
  }
}

bool Server::send_all(TcpStream &stream, const char *data, size_t total_bytes) {
  size_t current_bytes_sent = 0;
  while (current_bytes_sent < total_bytes) {
    ssize_t bytes_sent = stream.send(data + current_bytes_sent, total_bytes - current_bytes_sent);
    if (bytes_sent <= 0) {
      return false;
    }
    current_bytes_sent += static_cast<size_t>(bytes_sent);
  }
  return true;
}
