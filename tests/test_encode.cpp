#include <catch2/catch_test_macros.hpp>

#include "protocol.hpp"
#include <string>
#include <variant>

using namespace std::string_literals;

TEST_CASE("encode Ok with no payload is +OK", "[encode]") {
  REQUIRE(encode(Reply{Status::Ok, std::monostate{}}) == "+OK\r\n");
}

TEST_CASE("encode string payload is a bulk string", "[encode]") {
  REQUIRE(encode(Reply{Status::Ok, "bar"s}) == "$3\r\nbar\r\n");
}

TEST_CASE("encode NotFound is a null bulk string", "[encode]") {
  REQUIRE(encode(Reply{Status::NotFound, std::monostate{}}) == "$-1\r\n");
}

TEST_CASE("encode bool payload is an integer", "[encode]") {
  REQUIRE(encode(Reply{Status::Ok, true}) == ":1\r\n");
  REQUIRE(encode(Reply{Status::Ok, false}) == ":0\r\n");
}

TEST_CASE("encode Error is an error line", "[encode]") {
  REQUIRE(encode(Reply{Status::Error, "unknown command"s}) == "-ERR unknown command\r\n");
}

TEST_CASE("encode empty string", "[encode]") {
  REQUIRE(encode(Reply{Status::Ok, ""s}) == "$0\r\n\r\n");
}

TEST_CASE("encode string containing CRLF", "[encode]") {
  REQUIRE(encode(Reply{Status::Ok, "a\r\nb"s}) == "$4\r\na\r\nb\r\n");
}

TEST_CASE("encode string containing a zero byte", "[encode]") {
  REQUIRE(encode(Reply{Status::Ok, "a\0b"s}) == "$3\r\na\0b\r\n"s);
}
