cmake_minimum_required(VERSION 3.16)
project(minigit CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(ZLIB REQUIRED)

add_library(minigit_core src/object.cpp src/sha1.cpp)
target_include_directories(minigit_core PUBLIC src)
target_link_libraries(minigit_core PUBLIC ZLIB::ZLIB)
target_compile_options(minigit_core PUBLIC -Wall -Wextra)

add_executable(minigit src/main.cpp)
target_link_libraries(minigit PRIVATE minigit_core)

option(SANITIZE "Build with ASan/UBSan" OFF)
if(SANITIZE)
  target_compile_options(minigit_core PUBLIC -fsanitize=address,undefined -fno-omit-frame-pointer)
  target_link_options(minigit_core PUBLIC -fsanitize=address,undefined)
endif()