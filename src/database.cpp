#include "../include/database.hpp"
#include <optional>


void Database::set(const Key &k, Value v) { data_.insert_or_assign(k, std::move(v)); }

long long Database::del(std::span<const Key> keys) {
  long long removed = 0;
  for (const Key &k : keys) {
    removed += static_cast<long long>(data_.erase(k));
  }
  return removed;
}

std::optional<Value> Database::get(const Key &k) {
  auto it = data_.find(k);

  if (it == data_.end()) {
    return std::nullopt;
  }

  return it->second;
}

std::vector<std::optional<Value>> Database::mget(std::span<const Key> keys) {
  std::vector<std::optional<Value>> get_values{};
  get_values.reserve(keys.size());
  for(const Key& k: keys){
    auto it = data_.find(k);

    if(it == data_.end()){
      get_values.push_back(std::nullopt);
      continue;
    }
    
    get_values.push_back(it->second);
  }
  return get_values;
}
