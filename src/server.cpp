#include "server.hpp"

#include "dispatcher.hpp"
#include "protocol.hpp"
#include "tcp_stream.hpp"
#include <string>
#include <string_view>

Server::Server(int port) noexcept : db_(), listening_socket_(port) {}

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
      case DecodeStatus::BAD_INPUT:
        return;
      case DecodeStatus::NEED_MORE:
        needs_more = true;
        break;
      case DecodeStatus::OK:
        read_buffer.erase(0, decode_response.bytes_consumed);
        Reply dispatch_status = dispatch(db_, decode_response.args);
        std::string reply_string = encode(dispatch_status);
        const size_t total_bytes = reply_string.size();
        size_t current_bytes_sent = 0;
        while (current_bytes_sent < total_bytes) {
          ssize_t bytes_sent = stream.send(reply_string.data() + current_bytes_sent,
                                           reply_string.size() - current_bytes_sent);
          if (bytes_sent <= 0) {
            return;
          }
          current_bytes_sent += bytes_sent;
        }

        break;
      }
    }
  }
}
