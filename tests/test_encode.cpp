#include <catch2/catch_test_macros.hpp>

#include "protocol.hpp"
#include <optional>
#include <string>
#include <variant>
#include <vector>

using namespace std::string_literals;

TEST_CASE("encode Ok with no payload is +OK", "[encode]") {
  REQUIRE(encode(Reply{ReplyStatus::Ok, std::monostate{}}) == "+OK\r\n");
}

TEST_CASE("encode string payload is a bulk string", "[encode]") {
  REQUIRE(encode(Reply{ReplyStatus::Ok, "bar"s}) == "$3\r\nbar\r\n");
}

TEST_CASE("encode NotFound is a null bulk string", "[encode]") {
  REQUIRE(encode(Reply{ReplyStatus::NotFound, std::monostate{}}) == "$-1\r\n");
}

TEST_CASE("encode integer payload is an integer", "[encode]") {
  REQUIRE(encode(Reply{ReplyStatus::Ok, 1LL}) == ":1\r\n");
  REQUIRE(encode(Reply{ReplyStatus::Ok, 0LL}) == ":0\r\n");
}

TEST_CASE("encode Error is an error line", "[encode]") {
  REQUIRE(encode(Reply{ReplyStatus::Error, "unknown command"s}) == "-ERR unknown command\r\n");
  REQUIRE(encode(Reply{ReplyStatus::Error, "some message"s}) == "-ERR some message\r\n");
}

TEST_CASE("encode list payload is an array of bulk strings", "[encode]") {
  using Values = std::vector<std::optional<std::string>>;
  REQUIRE(encode(Reply{ReplyStatus::Ok, Values{"hi", std::nullopt, ""}}) ==
          "*3\r\n$2\r\nhi\r\n$-1\r\n$0\r\n\r\n");
}

TEST_CASE("encode empty string", "[encode]") {
  REQUIRE(encode(Reply{ReplyStatus::Ok, ""s}) == "$0\r\n\r\n");
}

TEST_CASE("encode string containing CRLF", "[encode]") {
  REQUIRE(encode(Reply{ReplyStatus::Ok, "a\r\nb"s}) == "$4\r\na\r\nb\r\n");
}

TEST_CASE("encode string containing a zero byte", "[encode]") {
  REQUIRE(encode(Reply{ReplyStatus::Ok, "a\0b"s}) == "$3\r\na\0b\r\n"s);
}
