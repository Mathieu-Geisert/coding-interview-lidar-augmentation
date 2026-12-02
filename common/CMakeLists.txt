add_library(common
  src/config.cpp
  src/logging.cpp)
target_include_directories(common PUBLIC include)

add_executable(common_test
  test/config_test.cpp
  test/grid_test.cpp
  test/logging_test.cpp
  test/math_test.cpp)
target_link_libraries(common_test PRIVATE common GTest::gtest_main)
gtest_discover_tests(common_test)
