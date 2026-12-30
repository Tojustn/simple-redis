#include <catch2/catch_test_macros.hpp>

#include "protocol.hpp"
#include "resp_helpers.hpp"
#include <string>
#include <vector>

using namespace std::string_literals;
using Args = std::vector<std::string>;

TEST_CASE("decode a SET request", "[decode]") {
  REQUIRE(decode("*3\r\n$3\r\nSET\r\n$3\r\nfoo\r\n$3\r\nbar\r\n").args == Args{"SET", "foo", "bar"});
}

TEST_CASE("decode a single-argument request", "[decode]") {
  REQUIRE(decode("*1\r\n$4\r\nPING\r\n").args == Args{"PING"});
}

TEST_CASE("decode an empty array", "[decode]") {
  REQUIRE(decode("*0\r\n").args.empty());
}

TEST_CASE("decode awkward values", "[decode]") {
  SECTION("empty string") {
    REQUIRE(decode("*2\r\n$3\r\nGET\r\n$0\r\n\r\n").args == Args{"GET", ""});
  }
  SECTION("value containing CRLF") {
    REQUIRE(decode("*2\r\n$3\r\nGET\r\n$4\r\na\r\nb\r\n").args == Args{"GET", "a\r\nb"});
  }
  SECTION("value containing a zero byte") {
    const std::string req = "*2\r\n$3\r\nGET\r\n$3\r\na\0b\r\n"s;
    REQUIRE(decode(req).args == Args{"GET", "a\0b"s});
  }
}

TEST_CASE("decode a SET cut off at every position returns empty", "[decode]") {
  const std::string full = encodeRequest({"SET", "foo", "bar"});
  REQUIRE(decode(full).args == Args{"SET", "foo", "bar"});
  for (size_t len = 0; len < full.size(); ++len) {
    INFO("prefix length " << len);
    REQUIRE(decode(std::string_view(full).substr(0, len)).args.empty());
  }
}

TEST_CASE("decode rejects bad input", "[decode]") {
  SECTION("wrong array symbol") {
    REQUIRE(decode("+1\r\n$4\r\nPING\r\n").args.empty());
  }
  SECTION("wrong bulk string symbol") {
    REQUIRE(decode("*1\r\n+4\r\nPING\r\n").args.empty());
  }
  SECTION("non-numeric array count") {
    REQUIRE(decode("*x\r\n$4\r\nPING\r\n").args.empty());
  }
  SECTION("non-numeric bulk length") {
    REQUIRE(decode("*1\r\n$abc\r\nPING\r\n").args.empty());
  }
  SECTION("negative length") {
    REQUIRE(decode("*1\r\n$-1\r\n").args.empty());
  }
  SECTION("length longer than the data") {
    REQUIRE(decode("*1\r\n$9\r\nPING\r\n").args.empty());
  }
  SECTION("length shorter than the data") {
    REQUIRE(decode("*1\r\n$2\r\nPING\r\n").args.empty());
  }
  SECTION("fewer elements than the count") {
    REQUIRE(decode("*2\r\n$4\r\nPING\r\n").args.empty());
  }
  SECTION("count over the limit") {
    REQUIRE(decode("*1025\r\n").args.empty());
  }
  SECTION("missing CRLF after header") {
    REQUIRE(decode("*1$4\r\nPING\r\n").args.empty());
  }
}

TEST_CASE("decode tells a wrong length apart from incomplete data", "[decode]") {
  SECTION("all the bytes are here but CRLF is in the wrong place") {
    REQUIRE(decode("*1\r\n$3\r\nbarXX\r\n").status == DecodeStatus::BAD_INPUT);
  }
  SECTION("data is still arriving") {
    REQUIRE(decode("*1\r\n$3\r\nba").status == DecodeStatus::NEED_MORE);
  }
  SECTION("data is here but CRLF is still arriving") {
    REQUIRE(decode("*1\r\n$3\r\nbar\r").status == DecodeStatus::NEED_MORE);
  }
}

TEST_CASE("decode limits the bulk length to 64 MB", "[decode]") {
  SECTION("exactly at the limit is allowed") {
    REQUIRE(decode("*1\r\n$67108864\r\n").status == DecodeStatus::NEED_MORE);
  }
  SECTION("one byte over is rejected before the data arrives") {
    REQUIRE(decode("*1\r\n$67108865\r\n").status == DecodeStatus::BAD_INPUT);
  }
  SECTION("largest possible length is rejected") {
    REQUIRE(decode("*1\r\n$18446744073709551615\r\n").status == DecodeStatus::BAD_INPUT);
  }
}

TEST_CASE("decode limits an unfinished header line to 64 bytes", "[decode]") {
  SECTION("array header at the limit may still be arriving") {
    REQUIRE(decode("*" + std::string(63, '1')).status == DecodeStatus::NEED_MORE);
  }
  SECTION("array header over the limit") {
    REQUIRE(decode("*" + std::string(64, '1')).status == DecodeStatus::BAD_INPUT);
  }
  SECTION("bulk header at the limit may still be arriving") {
    REQUIRE(decode("*1\r\n$" + std::string(63, '1')).status == DecodeStatus::NEED_MORE);
  }
  SECTION("bulk header over the limit") {
    REQUIRE(decode("*1\r\n$" + std::string(64, '1')).status == DecodeStatus::BAD_INPUT);
  }
  SECTION("a long command with finished headers is fine") {
    const std::string value(5000, 'x');
    REQUIRE(decode("*1\r\n$5000\r\n" + value + "\r\n").status == DecodeStatus::OK);
  }
}
