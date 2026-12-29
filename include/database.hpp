#pragma once

#include <optional>
#include <span>
#include <string>
#include <unordered_map>
#include <vector>

using Key = std::string;
using Value = std::string;

class Database {

public:
  // Currently going to support set, get delete
  void set(const Key &, Value);
  // Returns the number of keys actually removed
  long long del(std::span<const Key>);
  std::optional<Value> get(const Key &);
  std::vector<std::optional<Value>> mget(std::span<const Key>);

private:
  std::unordered_map<Key, Value> data_;
};
