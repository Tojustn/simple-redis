#pragma once
#include <string>
#include <variant>

enum class Status { Ok, NotFound, Error };

// Reply when user queries database
// Using a per shape variant
// monostate represents "nothing" for set, string is for get, bool is for del
struct Reply {
  Status status;
  std::variant<std::monostate, std::string, long long> payload;
};
