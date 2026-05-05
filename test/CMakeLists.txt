include(FetchContent)

set(PROJECT_TEST_NAME ${PROJECT_NAME}_tests)

FetchContent_Declare(
	googletest
	GIT_REPOSITORY https://github.com/google/googletest.git
	GIT_TAG v1.17.0
)
FetchContent_MakeAvailable(googletest)

set(CMAKE_MODULE_PATH ${cmake_modules_SOURCE_DIR})

add_executable(${PROJECT_NAME}_tests
  CDbcTest.cpp
  test_VERSION.cpp
  test_NS_.cpp
  test_BS_.cpp
)

target_link_libraries(${PROJECT_TEST_NAME} ${PROJECT_NAME} GTest::gtest_main)
target_compile_features(${PROJECT_TEST_NAME} PRIVATE cxx_std_17)

include(GoogleTest)
gtest_discover_tests(${PROJECT_TEST_NAME})

if (CMAKE_COMPILER_IS_GNUCXX)
  include(CodeCoverage)
  setup_target_for_coverage_gcovr_html(
      NAME gcovr
      EXECUTABLE $<TARGET_FILE:${PROJECT_TEST_NAME}>
      BASE_DIRECTORY "${PROJECT_SOURCE_DIR}/src"
      EXCLUDE "dir2/*")
endif()
