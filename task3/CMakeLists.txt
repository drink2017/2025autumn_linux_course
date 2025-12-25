cmake_minimum_required(VERSION 3.10)
project(ThreadPoolSort)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(threadPoolSort threadPoolSort.cc)
target_link_libraries(threadPoolSort pthread)