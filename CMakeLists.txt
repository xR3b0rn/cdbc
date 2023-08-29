
cmake_minimum_required(VERSION 3.12)

project("cdbc" VERSION 0.1.0)

include_directories("include")

option(BUILD_TESTS ON)

add_library(${PROJECT_NAME} SHARED "")
target_sources(${PROJECT_NAME} PRIVATE include/cdbc/cdbc.h src/cdbc_error.c src/cdbc_parse.c src/cdbc_count.c)
set_target_properties(${PROJECT_NAME} PROPERTIES PUBLIC_HEADER include/cdbc/cdbc.h)

if(${BUILD_TESTS})
	include(FetchContent)
	FetchContent_Declare(
		Catch2
		GIT_REPOSITORY https://github.com/catchorg/Catch2.git
		GIT_TAG v3.4.0)
	FetchContent_MakeAvailable(Catch2)
	add_executable(${PROJECT_NAME}_tests tests/main.cpp)
	target_link_libraries(${PROJECT_NAME}_tests ${PROJECT_NAME} Catch2WithMain)
	target_compile_features(${PROJECT_NAME}_tests PRIVATE cxx_std_17)
endif()

install(
    TARGETS ${PROJECT_NAME} EXPORT ${PROJECT_NAME}Targets
    DESTINATION ${CMAKE_INSTALL_LIBDIR}
    PUBLIC_HEADER DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/cdbc)
