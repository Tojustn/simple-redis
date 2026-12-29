#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <variant>
#include <vector>

enum class ReplyStatus : uint8_t { Ok, NotFound, Error };

// Reply when user queries database
// Using a per shape variant
// monostate is for set/del (outcome is in status), string is for get values and errors
struct Reply {
  ReplyStatus status;
  std::variant<std::monostate, std::string, long long, std::vector<std::optional<std::string>>> payload;
};
