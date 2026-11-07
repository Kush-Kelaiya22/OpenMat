add_executable(openmat_tests test_all.cpp)

target_link_libraries(openmat_tests PRIVATE
  openmat_core
  GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(openmat_tests)
