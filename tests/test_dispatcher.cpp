#include <catch2/catch_test_macros.hpp>

#include "dispatcher.hpp"
#include <string>
#include <variant>

TEST_CASE("dispatch SET stores the value", "[dispatch]") {
  Database db;
  const Reply r = dispatch(db, {"SET", "foo", "bar"});
  REQUIRE(r.status == Status::Ok);
  REQUIRE(std::holds_alternative<std::monostate>(r.payload));
  REQUIRE(db.get("foo") == "bar");
}

TEST_CASE("dispatch GET returns the value", "[dispatch]") {
  Database db;
  db.set("foo", "bar");
  const Reply r = dispatch(db, {"GET", "foo"});
  REQUIRE(r.status == Status::Ok);
  REQUIRE(std::get<std::string>(r.payload) == "bar");
}

TEST_CASE("dispatch GET missing key is NotFound", "[dispatch]") {
  Database db;
  REQUIRE(dispatch(db, {"GET", "nope"}).status == Status::NotFound);
}

TEST_CASE("dispatch DEL", "[dispatch]") {
  Database db;
  db.set("foo", "bar");
  REQUIRE(dispatch(db, {"DEL", "foo"}).status == Status::Ok);
  REQUIRE_FALSE(db.get("foo").has_value());
  REQUIRE(dispatch(db, {"DEL", "foo"}).status == Status::NotFound);
}

TEST_CASE("dispatch commands are case-insensitive", "[dispatch]") {
  Database db;
  REQUIRE(dispatch(db, {"set", "foo", "bar"}).status == Status::Ok);
  REQUIRE(std::get<std::string>(dispatch(db, {"GeT", "foo"}).payload) == "bar");
}

TEST_CASE("dispatch errors", "[dispatch]") {
  Database db;
  auto message = [](const Reply &r) { return std::get<std::string>(r.payload); };

  SECTION("empty command") {
    const Reply r = dispatch(db, {});
    REQUIRE(r.status == Status::Error);
    REQUIRE(message(r) == "empty command");
  }
  SECTION("unknown command") {
    const Reply r = dispatch(db, {"FLY"});
    REQUIRE(r.status == Status::Error);
    REQUIRE(message(r) == "unknown command");
  }
  SECTION("wrong argument counts") {
    REQUIRE(message(dispatch(db, {"SET", "foo"})) == "wrong number of arguments for SET");
    REQUIRE(message(dispatch(db, {"GET"})) == "wrong number of arguments for GET");
    REQUIRE(message(dispatch(db, {"DEL", "a", "b"})) == "wrong number of arguments for DEL");
  }
}
