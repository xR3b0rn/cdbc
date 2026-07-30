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
  test_BU_.cpp
  test_BO_SG_.cpp
  test_BO_TX_BU_.cpp
  test_ENVVAR_DATA_.cpp
  test_EV_.cpp
  test_SGTYPE_.cpp
  test_VAL_TABLE_.cpp
  test_CM_.cpp
  test_BA_DEF_.cpp
  test_BA_DEF_DEF_.cpp
  test_BA_DEF_REL_.cpp
  test_BA_.cpp
  test_VAL_.cpp
  test_SIG_GROUP_.cpp
  test_SIG_VALTYPE_.cpp
  test_SG_MUL_VAL_.cpp
  test_CantoolsCorpus.cpp
)

target_link_libraries(${PROJECT_TEST_NAME} ${PROJECT_NAME} GTest::gtest_main)
target_compile_features(${PROJECT_TEST_NAME} PRIVATE cxx_std_17)
target_compile_definitions(${PROJECT_TEST_NAME} PRIVATE
  CDBC_CANTOOLS_CORPUS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data/dbc")

include(GoogleTest)
gtest_discover_tests(${PROJECT_TEST_NAME})

find_program(GCOVR_PATH gcovr)
if (CMAKE_COMPILER_IS_GNUCXX AND GCOVR_PATH)
  include(CodeCoverage)
  setup_target_for_coverage_gcovr_html(
      NAME gcovr
      EXECUTABLE $<TARGET_FILE:${PROJECT_TEST_NAME}>
      BASE_DIRECTORY "${PROJECT_SOURCE_DIR}/src"
      EXCLUDE "dir2/*")
endif()
