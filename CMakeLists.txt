
cmake_minimum_required(VERSION 3.12)

project("cdbc" VERSION 0.1.0)

include(FetchContent)

include_directories("include")

option(CDBC_BUILD_TESTS "Build the cdbc test suite" ON)

add_library(${PROJECT_NAME} SHARED ""
  src/cdbc.c
  src/cdbc_tree.c
  src/cdbc_error.c
  src/cdbc_free.c
  src/cdbc_cmp.c
)

if(${CDBC_BUILD_TESTS})
  FetchContent_Declare(
    cmake_modules
    GIT_REPOSITORY https://github.com/bilke/cmake-modules.git
    GIT_TAG 721bc26b5b2955f6973b26abd67954f58d694b38
  )
  FetchContent_MakeAvailable(
    cmake_modules
  )
  set(CMAKE_MODULE_PATH ${cmake_modules_SOURCE_DIR})
  if (CMAKE_COMPILER_IS_GNUCXX)
    include(CodeCoverage)
    append_coverage_compiler_flags_to_target(${PROJECT_NAME})
  endif()
  enable_testing()
  add_subdirectory(tests)
endif()

install(
    TARGETS ${PROJECT_NAME} EXPORT ${PROJECT_NAME}Targets
    DESTINATION ${CMAKE_INSTALL_LIBDIR}
    PUBLIC_HEADER DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/cdbc)
