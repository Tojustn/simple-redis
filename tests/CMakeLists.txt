include(FetchContent)

FetchContent_Declare(
  Catch2
  GIT_REPOSITORY https://github.com/catchorg/Catch2.git
  GIT_TAG v3.8.1
)
FetchContent_MakeAvailable(Catch2)

add_executable(simple_redis_tests
  test_placeholder.cpp
  test_database.cpp
  test_encode.cpp
  test_decode.cpp
  test_dispatcher.cpp
  test_end_to_end.cpp
)
target_link_libraries(simple_redis_tests PRIVATE
  simple_redis_lib
  simple_redis_options
  Catch2::Catch2WithMain
)

include(Catch)
catch_discover_tests(simple_redis_tests)
