find_package(Threads REQUIRED)

add_executable(augment_samples augment_samples.cpp)
target_link_libraries(augment_samples PRIVATE augmentation Threads::Threads)
