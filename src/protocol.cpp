#include "protocol.hpp"
#include <charconv>
#include <format>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace{
  constexpr size_t MAX_BULK_LENGTH = 64*1024*1024;
  constexpr size_t MAX_HEADER_LENGTH = 64;
}
// splits at the next \r\n, or after exactly `length` bytes if given
std::optional<std::string_view> fetchNextField(std::string_view &cur,
                                               std::optional<size_t> length = std::nullopt) {
  const size_t end = length ? *length : cur.find("\r\n");
  // also catches npos, since npos > cur.size()
  if (end > cur.size() || cur.size() - end < 2 || cur.substr(end, 2) != "\r\n") {
    return std::nullopt;
  }
  const auto field = cur.substr(0, end);
  cur.remove_prefix(end + 2);
  return field;
}

std::optional<size_t> parseLength(std::string_view field, char symbol) {
  if (!field.starts_with(symbol))
    return std::nullopt;
  field.remove_prefix(1);
  size_t value = 0;
  const char *end = field.data() + field.size();
  const auto result = std::from_chars(field.data(), end, value);
  if (result.ec != std::errc{} || result.ptr != end)
    return std::nullopt;
  return value;
}

DecodeResponse decode(std::string_view request) {
  const size_t starting_size = request.size();
  const auto header = fetchNextField(request);
  // if fetchNextField finds no \r\n
  if (!header){
    if(request.size() > MAX_HEADER_LENGTH)
      return {DecodeStatus::BAD_INPUT, {}};
    return {DecodeStatus::NEED_MORE, {}};
  }
  const auto count = parseLength(*header, '*');
  if (!count || *count > 1024)
    return {DecodeStatus::BAD_INPUT, {}};

  std::vector<std::string> args;
  args.reserve(*count);

  for (size_t i = 0; i < *count; ++i) {
    const auto field = fetchNextField(request);
    if (!field){
      if(request.size() > MAX_HEADER_LENGTH){
        return {DecodeStatus::BAD_INPUT, {}};
      }
      return {DecodeStatus::NEED_MORE, {}};
  }
    const auto length = parseLength(*field, '$');
    if (!length || *length > MAX_BULK_LENGTH)
      return {DecodeStatus::BAD_INPUT, {}};
    const auto str = fetchNextField(request, *length);
    if (!str) {
      // all the bytes are here, so the \r\n is in the wrong place
      if (request.size() >= *length + 2)
        return {DecodeStatus::BAD_INPUT, {}};
      return {DecodeStatus::NEED_MORE, {}};
    }
    args.emplace_back(*str);
  }
  return {DecodeStatus::OK, std::move(args), starting_size - request.size()};
}

// encode a reply into a RESP string to send
std::string encode(const Reply &reply) {
  if (reply.status == ReplyStatus::Error) {
    return std::format("-ERR {}\r\n", std::get<std::string>(reply.payload));
  }
  if (reply.status == ReplyStatus::NotFound) {
    return "$-1\r\n";
  }
  if (const auto *s = std::get_if<std::string>(&reply.payload)) {
    return std::format("${}\r\n{}\r\n", s->size(), *s);
  }
  if (const auto *n = std::get_if<long long>(&reply.payload)) {
    return std::format(":{}\r\n", *n);
  }
  if(const auto *n = std::get_if<std::vector<std::optional<std::string>>>(&reply.payload)){
    const auto num_elements = n->size();
    std::string return_string = "";
    return_string.append(std::format("*{}\r\n", num_elements));
    for(const auto& element: *n){
      if( element == std::nullopt){
        return_string.append("$-1\r\n");
      }
      else{
        return_string.append(std::format("${}\r\n{}\r\n", element->size(), *element));
      }
    }
    return return_string;
  }
  return "+OK\r\n";
}
