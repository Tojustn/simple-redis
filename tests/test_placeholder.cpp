#include <catch2/catch_test_macros.hpp>

#include "placeholder.hpp"

TEST_CASE("placeholder") { REQUIRE(simple_redis::placeholder()); }
