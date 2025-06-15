include(FetchContent)

FetchContent_Declare(
	googletest
	GIT_REPOSITORY https://github.com/google/googletest.git
	GIT_TAG v1.17.0)
FetchContent_MakeAvailable(googletest)

add_executable(${PROJECT_NAME}_tests test_main.cpp test_VERSION.cpp test_NS_.cpp test_BU_.cpp test_VAL_TABLE_.cpp)
target_link_libraries(${PROJECT_NAME}_tests ${PROJECT_NAME} GTest::gtest_main)
target_compile_features(${PROJECT_NAME}_tests PRIVATE cxx_std_17)

include(GoogleTest)
gtest_discover_tests(${PROJECT_NAME}_tests)
