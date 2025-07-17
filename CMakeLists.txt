
cmake_minimum_required(VERSION 3.12)

project("cdbc" VERSION 0.1.0)

include_directories("include")

option(BUILD_TESTS ON)

add_library(${PROJECT_NAME} SHARED ""
  src/cdbc.c
  src/cdbc_error.c
  src/cdbc_cmp.c
)

if(${CDBC_BUILD_TESTS})
  enable_testing()
  add_subdirectory(test)
endif()

install(
    TARGETS ${PROJECT_NAME} EXPORT ${PROJECT_NAME}Targets
    DESTINATION ${CMAKE_INSTALL_LIBDIR}
    PUBLIC_HEADER DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/cdbc)
