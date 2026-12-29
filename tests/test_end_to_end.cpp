#include <catch2/catch_test_macros.hpp>

#include "dispatcher.hpp"
#include "protocol.hpp"
#include "resp_helpers.hpp"
#include <string>
#include <vector>

using namespace std::string_literals;

namespace {

// The full server loop: encode a request, decode it, dispatch it, encode the reply.
std::string roundTrip(Database &db, const std::vector<std::string> &args) {
  const std::string request = encodeRequest(args);
  const auto decoded = decode(request);
  REQUIRE(decoded.args == args);
  return encode(dispatch(db, decoded.args));
}

} // namespace

TEST_CASE("end to end SET, GET, DEL", "[e2e]") {
  Database db;
  REQUIRE(roundTrip(db, {"SET", "foo", "bar"}) == "+OK\r\n");
  REQUIRE(roundTrip(db, {"GET", "foo"}) == "$3\r\nbar\r\n");
  REQUIRE(roundTrip(db, {"DEL", "foo"}) == ":1\r\n");
  REQUIRE(roundTrip(db, {"GET", "foo"}) == "$-1\r\n");
  REQUIRE(roundTrip(db, {"DEL", "foo"}) == ":0\r\n");
}

TEST_CASE("end to end multi-key DEL and MGET", "[e2e]") {
  Database db;
  roundTrip(db, {"SET", "a", "hi"});
  roundTrip(db, {"SET", "b", "bar"});
  REQUIRE(roundTrip(db, {"MGET", "a", "missing", "b"}) == "*3\r\n$2\r\nhi\r\n$-1\r\n$3\r\nbar\r\n");
  REQUIRE(roundTrip(db, {"DEL", "a", "missing", "b"}) == ":2\r\n");
  REQUIRE(roundTrip(db, {"MGET", "a", "b"}) == "*2\r\n$-1\r\n$-1\r\n");
}

TEST_CASE("end to end SET overwrites", "[e2e]") {
  Database db;
  roundTrip(db, {"SET", "k", "one"});
  roundTrip(db, {"SET", "k", "two"});
  REQUIRE(roundTrip(db, {"GET", "k"}) == "$3\r\ntwo\r\n");
}

TEST_CASE("end to end awkward values survive the loop", "[e2e]") {
  Database db;
  SECTION("empty string") {
    roundTrip(db, {"SET", "k", ""});
    REQUIRE(roundTrip(db, {"GET", "k"}) == "$0\r\n\r\n");
  }
  SECTION("value containing CRLF") {
    roundTrip(db, {"SET", "k", "a\r\nb"});
    REQUIRE(roundTrip(db, {"GET", "k"}) == "$4\r\na\r\nb\r\n");
  }
  SECTION("value containing a zero byte") {
    roundTrip(db, {"SET", "k", "a\0b"s});
    REQUIRE(roundTrip(db, {"GET", "k"}) == "$3\r\na\0b\r\n"s);
  }
}

TEST_CASE("end to end errors", "[e2e]") {
  Database db;
  REQUIRE(roundTrip(db, {"FLY"}) == "-ERR unknown command\r\n");
  REQUIRE(roundTrip(db, {"GET"}) == "-ERR wrong number of arguments for GET\r\n");
}
