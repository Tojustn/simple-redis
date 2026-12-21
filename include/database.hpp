#pragma once

#include <optional>
#include <string>
#include <unordered_map>

using Key = std::string;
using Value = std::string;

class Database {

public:
  // Currently going to support set, get delete
  void set(const Key &, Value);
  bool del(const Key &);
  std::optional<Value> get(const Key &);

private:
  std::unordered_map<Key, Value> data_;
};
