#include "dispatcher.hpp"

#include <algorithm>
#include <cctype>
#include <span>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace {

std::string toUpper(std::string s) {
  std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return std::toupper(c); });
  return s;
}

} // namespace

Reply dispatch(Database &db, const std::vector<std::string> &args) {
  if (args.empty()) {
    return Reply{ReplyStatus::Error, std::string("empty command")};
  }

  const std::string cmd = toUpper(args[0]);

  if (cmd == "SET") {
    if (args.size() != 3)
      return Reply{ReplyStatus::Error, std::string("wrong number of arguments for SET")};
    db.set(args[1], args[2]);
    return Reply{ReplyStatus::Ok, std::monostate{}};
  }
  if (cmd == "GET") {
    if (args.size() != 2)
      return Reply{ReplyStatus::Error, std::string("wrong number of arguments for GET")};
    auto v = db.get(args[1]);
    if (!v)
      return Reply{ReplyStatus::NotFound, std::monostate{}};
    return Reply{ReplyStatus::Ok, std::move(*v)};
  }
  if (cmd == "DEL") {
    if (args.size() < 2)
      return Reply{ReplyStatus::Error, std::string("wrong number of arguments for DEL")};
    
    return Reply{ReplyStatus::Ok, db.del(std::span(args).subspan(1))};
  }
  if(cmd == "MGET"){
    if(args.size() < 2){
        return Reply{ReplyStatus::Error, std::string("wrong number of arguments for MGET")};
    }
    return Reply{ReplyStatus::Ok, db.mget(std::span(args).subspan(1))};
  }

  return Reply{ReplyStatus::Error, std::string("unknown command")};
}
