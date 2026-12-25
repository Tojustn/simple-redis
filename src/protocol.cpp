#include "protocol.hpp"
#include <charconv>
#include <format>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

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

// "*3" or "$4" -> the number after the symbol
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
  const auto header = fetchNextField(request);
  if (!header)
    return {DecodeStatus::NEED_MORE, {}};
  const auto count = parseLength(*header, '*');
  if (!count || *count > 1024)
    return {DecodeStatus::BAD_INPUT, {}};

  std::vector<std::string> args;
  args.reserve(*count);

  for (size_t i = 0; i < *count; ++i) {
    const auto field = fetchNextField(request);
    if (!field)
      return {DecodeStatus::NEED_MORE, {}};
    const auto length = parseLength(*field, '$');
    if (!length)
      return {DecodeStatus::BAD_INPUT, {}};
    const auto str = fetchNextField(request, *length);
    if (!str)
      return {DecodeStatus::NEED_MORE, {}};
    args.emplace_back(*str);
  }
  return {DecodeStatus::OK, std::move(args)};
}

// encode a reply into a RESP string to send
std::string encode(const Reply &reply) {
  if (reply.status == Status::Error) {
    return "-ERR unknown command\r\n";
  }
  if (reply.status == Status::NotFound) {
    return "$-1\r\n";
  }
  if (const auto *s = std::get_if<std::string>(&reply.payload)) {
    return std::format("${}\r\n{}\r\n", s->size(), *s);
  }
  if (const bool *b = std::get_if<bool>(&reply.payload)) {
    return std::format(":{}\r\n", static_cast<int>(*b));
  }
  return "+OK\r\n";
}
