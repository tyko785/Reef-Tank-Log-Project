cmake_minimum_required(VERSION 3.14)
project(ReefLog CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG v1.15.2
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

# Core library: everything except main(), so tests and the app share it.
file(GLOB REEF_SOURCES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/code/*.cpp)
add_library(reeflib ${REEF_SOURCES})
target_include_directories(reeflib PUBLIC ${CMAKE_SOURCE_DIR}/code)

# Interactive application
if(EXISTS ${CMAKE_SOURCE_DIR}/app/main.cpp)
  add_executable(reef_log app/main.cpp)
  target_link_libraries(reef_log reeflib)
endif()

# Google Test suite
enable_testing()
file(GLOB TEST_SOURCES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/tests/*.cpp)
add_executable(reef_tests ${TEST_SOURCES})
target_link_libraries(reef_tests reeflib GTest::gtest_main)
target_compile_definitions(reef_tests PRIVATE
  TEST_DATA_DIR="${CMAKE_SOURCE_DIR}/tests/data"
  PROJECT_DATA_DIR="${CMAKE_SOURCE_DIR}/data")
include(GoogleTest)
gtest_discover_tests(reef_tests)
