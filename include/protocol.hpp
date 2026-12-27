#pragma once
#include "reply.hpp"
#include <string>
#include <string_view>
#include <vector>

enum class DecodeStatus { OK, NEED_MORE, BAD_INPUT };

struct DecodeResponse {
  DecodeStatus status;
  std::vector<std::string> args;
  int bytes_consumed;
};
// encode a reply into a string (acting as raw bytes) to send
std::string encode(const Reply &);

DecodeResponse decode(std::string_view);
