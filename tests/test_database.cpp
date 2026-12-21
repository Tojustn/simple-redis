#include <catch2/catch_test_macros.hpp>

#include "database.hpp"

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

TEST_CASE("del removes existing key and returns true", "[database]") {
  Database db;
  db.set("foo", "bar");

  REQUIRE(db.del("foo") == true);
  REQUIRE_FALSE(db.get("foo").has_value());
}

TEST_CASE("del missing key returns false", "[database]") {
  Database db;
  REQUIRE(db.del("missing") == false);
}

TEST_CASE("del twice returns true then false", "[database]") {
  Database db;
  db.set("foo", "bar");

  REQUIRE(db.del("foo") == true);
  REQUIRE(db.del("foo") == false);
}

TEST_CASE("set after del stores new value", "[database]") {
  Database db;
  db.set("foo", "first");
  REQUIRE(db.del("foo") == true);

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

  REQUIRE(db.del("a") == true);
  REQUIRE_FALSE(db.get("a").has_value());
  REQUIRE(db.get("b") == "2");
}

TEST_CASE("empty key and empty value are supported", "[database]") {
  Database db;
  db.set("", "");

  auto value = db.get("");
  REQUIRE(value.has_value());
  REQUIRE(*value == "");
  REQUIRE(db.del("") == true);
  REQUIRE_FALSE(db.get("").has_value());
}
