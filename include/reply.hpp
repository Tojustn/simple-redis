#pragma once
#include <cstdint>
#include <string>
#include <variant>

enum class Status : uint8_t { Ok, NotFound, Error };

// Reply when user queries database
// Using a per shape variant
// monostate is for set/del (outcome is in status), string is for get values and errors
struct Reply {
  Status status;
  std::variant<std::monostate, std::string, bool> payload;
};
