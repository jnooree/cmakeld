enable_testing()

include(GoogleTest)

add_executable(cmaked_tests
  cmake_document_test.cpp
  config_test.cpp
)
target_link_libraries(cmaked_tests
  PRIVATE
  cmaked_lib
  GTest::gtest
  GTest::gtest_main
)

gtest_discover_tests(cmaked_tests)
