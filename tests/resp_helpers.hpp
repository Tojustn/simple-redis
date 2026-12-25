#pragma once
#include <string>
#include <vector>

// Builds a RESP request (array of bulk strings), the way a client would send it.
inline std::string encodeRequest(const std::vector<std::string> &args) {
  std::string out = "*" + std::to_string(args.size()) + "\r\n";
  for (const auto &a : args) {
    out += "$" + std::to_string(a.size()) + "\r\n" + a + "\r\n";
  }
  return out;
}
