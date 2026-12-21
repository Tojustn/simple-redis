#include "../include/database.hpp"
#include <optional>

void Database::set(const Key &k, Value v) { data_.insert_or_assign(k, std::move(v)); }

bool Database::del(const Key &k) { return data_.erase(k) > 0; };

std::optional<Value> Database::get(const Key &k) {
  auto it = data_.find(k);

  if (it == data_.end()) {
    return std::nullopt;
  }

  return it->second;
}
