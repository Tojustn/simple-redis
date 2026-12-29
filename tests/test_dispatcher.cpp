#include <catch2/catch_test_macros.hpp>

#include "dispatcher.hpp"
#include <optional>
#include <string>
#include <variant>
#include <vector>

TEST_CASE("dispatch SET stores the value", "[dispatch]") {
  Database db;
  const Reply r = dispatch(db, {"SET", "foo", "bar"});
  REQUIRE(r.status == ReplyStatus::Ok);
  REQUIRE(std::holds_alternative<std::monostate>(r.payload));
  REQUIRE(db.get("foo") == "bar");
}

TEST_CASE("dispatch GET returns the value", "[dispatch]") {
  Database db;
  db.set("foo", "bar");
  const Reply r = dispatch(db, {"GET", "foo"});
  REQUIRE(r.status == ReplyStatus::Ok);
  REQUIRE(std::get<std::string>(r.payload) == "bar");
}

TEST_CASE("dispatch GET missing key is NotFound", "[dispatch]") {
  Database db;
  REQUIRE(dispatch(db, {"GET", "nope"}).status == ReplyStatus::NotFound);
}

TEST_CASE("dispatch DEL returns the number of keys removed", "[dispatch]") {
  Database db;
  db.set("foo", "bar");

  const Reply first = dispatch(db, {"DEL", "foo"});
  REQUIRE(first.status == ReplyStatus::Ok);
  REQUIRE(std::get<long long>(first.payload) == 1);
  REQUIRE_FALSE(db.get("foo").has_value());

  const Reply second = dispatch(db, {"DEL", "foo"});
  REQUIRE(second.status == ReplyStatus::Ok);
  REQUIRE(std::get<long long>(second.payload) == 0);
}

TEST_CASE("dispatch DEL with multiple keys", "[dispatch]") {
  Database db;
  db.set("a", "1");
  db.set("b", "2");

  const Reply r = dispatch(db, {"DEL", "a", "missing", "b"});
  REQUIRE(r.status == ReplyStatus::Ok);
  REQUIRE(std::get<long long>(r.payload) == 2);
  REQUIRE_FALSE(db.get("a").has_value());
  REQUIRE_FALSE(db.get("b").has_value());
}

TEST_CASE("dispatch MGET", "[dispatch]") {
  Database db;
  db.set("a", "1");
  db.set("b", "2");
  using Values = std::vector<std::optional<std::string>>;

  SECTION("multiple keys") {
    const Reply r = dispatch(db, {"MGET", "a", "missing", "b"});
    REQUIRE(r.status == ReplyStatus::Ok);
    REQUIRE(std::get<Values>(r.payload) == Values{"1", std::nullopt, "2"});
  }
  SECTION("one key still returns a list") {
    const Reply r = dispatch(db, {"MGET", "a"});
    REQUIRE(std::get<Values>(r.payload) == Values{"1"});
  }
  SECTION("all keys missing is still Ok") {
    const Reply r = dispatch(db, {"MGET", "missing"});
    REQUIRE(r.status == ReplyStatus::Ok);
    REQUIRE(std::get<Values>(r.payload) == Values{std::nullopt});
  }
}

TEST_CASE("dispatch commands are case-insensitive", "[dispatch]") {
  Database db;
  REQUIRE(dispatch(db, {"set", "foo", "bar"}).status == ReplyStatus::Ok);
  REQUIRE(std::get<std::string>(dispatch(db, {"GeT", "foo"}).payload) == "bar");
}

TEST_CASE("dispatch errors", "[dispatch]") {
  Database db;
  auto message = [](const Reply &r) { return std::get<std::string>(r.payload); };

  SECTION("empty command") {
    const Reply r = dispatch(db, {});
    REQUIRE(r.status == ReplyStatus::Error);
    REQUIRE(message(r) == "empty command");
  }
  SECTION("unknown command") {
    const Reply r = dispatch(db, {"FLY"});
    REQUIRE(r.status == ReplyStatus::Error);
    REQUIRE(message(r) == "unknown command");
  }
  SECTION("wrong argument counts") {
    REQUIRE(message(dispatch(db, {"SET", "foo"})) == "wrong number of arguments for SET");
    REQUIRE(message(dispatch(db, {"GET"})) == "wrong number of arguments for GET");
    REQUIRE(message(dispatch(db, {"DEL"})) == "wrong number of arguments for DEL");
    REQUIRE(message(dispatch(db, {"MGET"})) == "wrong number of arguments for MGET");
  }
}
