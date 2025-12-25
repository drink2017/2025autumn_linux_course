cmake_minimum_required(VERSION 3.10)
project(CachedFileDemo)

set(CMAKE_CXX_STANDARD 11)

add_subdirectory(googletest)
include_directories(${gtest_SOURCE_DIR}/include ${gtest_SOURCE_DIR})

include_directories(include)
#add_executable(main src/main.cc src/CachedFile.cc)
add_executable(runTests src/test_CachedFile.cc src/CachedFile.cc)
target_link_libraries(runTests gtest gtest_main pthread)