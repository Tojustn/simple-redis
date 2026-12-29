#include <catch2/catch_test_macros.hpp>

#include "database.hpp"
#include <optional>
#include <span>
#include <vector>

namespace {

long long delOne(Database &db, const Key &k) { return db.del(std::span(&k, 1)); }

} // namespace

TEST_CASE("get missing key returns nullopt", "[database]") {
  Database db;
  REQUIRE_FALSE(db.get("missing").has_value());
}

TEST_CASE("set and get store and retrieve value", "[database]") {
  Database db;
  db.set("foo", "bar");

  auto value = db.get("foo");
  REQUIRE(value.has_value());
  REQUIRE(*value == "bar");
}

TEST_CASE("set overwrites existing key", "[database]") {
  Database db;
  db.set("foo", "bar");
  db.set("foo", "baz");

  auto value = db.get("foo");
  REQUIRE(value.has_value());
  REQUIRE(*value == "baz");
}

TEST_CASE("del removes existing key and returns 1", "[database]") {
  Database db;
  db.set("foo", "bar");

  REQUIRE(delOne(db, "foo") == 1);
  REQUIRE_FALSE(db.get("foo").has_value());
}

TEST_CASE("del missing key returns 0", "[database]") {
  Database db;
  REQUIRE(delOne(db, "missing") == 0);
}

TEST_CASE("del twice returns 1 then 0", "[database]") {
  Database db;
  db.set("foo", "bar");

  REQUIRE(delOne(db, "foo") == 1);
  REQUIRE(delOne(db, "foo") == 0);
}

TEST_CASE("set after del stores new value", "[database]") {
  Database db;
  db.set("foo", "first");
  REQUIRE(delOne(db, "foo") == 1);

  db.set("foo", "second");
  auto value = db.get("foo");
  REQUIRE(value.has_value());
  REQUIRE(*value == "second");
}

TEST_CASE("operations on one key do not affect other keys", "[database]") {
  Database db;
  db.set("a", "1");
  db.set("b", "2");

  db.set("a", "10");
  REQUIRE(db.get("a") == "10");
  REQUIRE(db.get("b") == "2");

  REQUIRE(delOne(db, "a") == 1);
  REQUIRE_FALSE(db.get("a").has_value());
  REQUIRE(db.get("b") == "2");
}

TEST_CASE("empty key and empty value are supported", "[database]") {
  Database db;
  db.set("", "");

  auto value = db.get("");
  REQUIRE(value.has_value());
  REQUIRE(*value == "");
  REQUIRE(delOne(db, "") == 1);
  REQUIRE_FALSE(db.get("").has_value());
}

TEST_CASE("del with multiple keys removes them all and returns the count", "[database]") {
  Database db;
  db.set("a", "1");
  db.set("b", "2");
  db.set("c", "3");

  REQUIRE(db.del(std::vector<Key>{"a", "b"}) == 2);
  REQUIRE_FALSE(db.get("a").has_value());
  REQUIRE_FALSE(db.get("b").has_value());
  REQUIRE(db.get("c") == "3");
}

TEST_CASE("del with multiple keys only counts keys that existed", "[database]") {
  Database db;
  db.set("a", "1");
  db.set("b", "2");

  REQUIRE(db.del(std::vector<Key>{"a", "missing", "b"}) == 2);
}

TEST_CASE("del counts a repeated key once", "[database]") {
  Database db;
  db.set("a", "1");

  REQUIRE(db.del(std::vector<Key>{"a", "a"}) == 1);
}

TEST_CASE("mget returns values in key order with nullopt for missing keys", "[database]") {
  Database db;
  db.set("a", "1");
  db.set("b", "2");

  const std::vector<std::optional<Value>> expected{"2", std::nullopt, "1"};
  REQUIRE(db.mget(std::vector<Key>{"b", "missing", "a"}) == expected);
}

TEST_CASE("mget returns a repeated key each time", "[database]") {
  Database db;
  db.set("a", "1");

  const std::vector<std::optional<Value>> expected{"1", "1"};
  REQUIRE(db.mget(std::vector<Key>{"a", "a"}) == expected);
}

TEST_CASE("mget distinguishes an empty value from a missing key", "[database]") {
  Database db;
  db.set("empty", "");

  const std::vector<std::optional<Value>> expected{"", std::nullopt};
  REQUIRE(db.mget(std::vector<Key>{"empty", "missing"}) == expected);
}
