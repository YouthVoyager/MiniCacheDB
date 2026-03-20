cmake_minimum_required(VERSION 3.20)

project(MiniCacheDB VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if (NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

add_executable(minicachedb
  src/main.cpp
)

target_include_directories(minicachedb
  PRIVATE ${PROJECT_SOURCE_DIR}/include
)

if (CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  target_compile_options(minicachedb PRIVATE
    -Wall
    -Wextra
    -Wpedantic
    -Wconversion
    -Wshadow
    -g
    -O0
  )
  target_link_options(minicachedb PRIVATE
    -fuse-ld=lld
  )
endif()