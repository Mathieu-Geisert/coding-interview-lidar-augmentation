add_library(augmentation
  src/factory.cpp
  src/horizontal_flip.cpp
  src/lidar_augmenter.cpp
  src/pipeline.cpp
  src/random_dropout.cpp)
target_include_directories(augmentation PUBLIC include)
target_link_libraries(augmentation PUBLIC common)

add_executable(augmentation_test
  test/horizontal_flip_test.cpp
  test/lidar_augmenter_test.cpp
  test/pipeline_test.cpp
  test/random_dropout_test.cpp)
target_link_libraries(augmentation_test PRIVATE augmentation GTest::gtest_main)
gtest_discover_tests(augmentation_test)
