cmake_minimum_required(VERSION 3.20)

project(MiniCacheDB VERSION 0.1.0 LANGUAGES CXX)

include(FetchContent)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if (NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

option(MINICACHEDB_BUILD_TESTS "Build MiniCacheDB tests" ON)
option(MINICACHEDB_ENABLE_ASAN "Enable AddressSanitizer" OFF)
option(MINICACHEDB_ENABLE_UBSAN "Enable UndefinedBehaviorSanitizer" OFF)

set(SPDLOG_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(SPDLOG_BUILD_EXAMPLE OFF CACHE BOOL "" FORCE)
set(SPDLOG_BUILD_BENCH OFF CACHE BOOL "" FORCE)
set(SPDLOG_BUILD_SHARED OFF CACHE BOOL "" FORCE)

set(TOMLPLUSPLUS_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(TOMLPLUSPLUS_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
  spdlog
  GIT_REPOSITORY https://github.com/gabime/spdlog.git
  GIT_TAG v1.14.1
  GIT_SHALLOW TRUE
)

FetchContent_Declare(
  tomlplusplus
  GIT_REPOSITORY https://github.com/marzer/tomlplusplus.git
  GIT_TAG v3.4.0
  GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(spdlog tomlplusplus)

add_library(mcdb_project_options INTERFACE)
target_compile_features(mcdb_project_options INTERFACE cxx_std_17)
target_compile_definitions(mcdb_project_options INTERFACE
  MINICACHEDB_VERSION="${PROJECT_VERSION}"
)

function(mcdb_apply_common_settings target_name)
  target_include_directories(${target_name}
    PUBLIC ${PROJECT_SOURCE_DIR}/include
  )
  target_link_libraries(${target_name}
    PUBLIC mcdb_project_options
  )

  if (CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(${target_name} PRIVATE
      -Wall
      -Wextra
      -Wpedantic
      -Wconversion
      -Wshadow
    )
  endif()

  if (CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    target_link_options(${target_name} PRIVATE
      -fuse-ld=lld
    )
  endif()

  if ((MINICACHEDB_ENABLE_ASAN OR MINICACHEDB_ENABLE_UBSAN)
      AND CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    set(sanitizers "")

    if (MINICACHEDB_ENABLE_ASAN)
      list(APPEND sanitizers "address")
    endif()

    if (MINICACHEDB_ENABLE_UBSAN)
      list(APPEND sanitizers "undefined")
    endif()

    list(JOIN sanitizers "," sanitizer_list)

    target_compile_options(${target_name} PRIVATE
      -fsanitize=${sanitizer_list}
      -fno-omit-frame-pointer
    )
    target_link_options(${target_name} PRIVATE
      -fsanitize=${sanitizer_list}
      -fno-omit-frame-pointer
    )
  endif()
endfunction()

add_library(mcdb_common
  src/common/logging.cpp
)
target_link_libraries(mcdb_common
  PUBLIC spdlog::spdlog
)
mcdb_apply_common_settings(mcdb_common)

add_library(mcdb_config
  src/config/config.cpp
)
target_link_libraries(mcdb_config
  PUBLIC tomlplusplus::tomlplusplus
)
mcdb_apply_common_settings(mcdb_config)

add_library(mcdb_server
  src/server/server.cpp
)
target_link_libraries(mcdb_server
  PUBLIC mcdb_config
  PRIVATE mcdb_common
)
mcdb_apply_common_settings(mcdb_server)

add_library(mcdb_app
  src/app/app.cpp
)
target_link_libraries(mcdb_app
  PUBLIC mcdb_config
  PRIVATE mcdb_common mcdb_server
)
mcdb_apply_common_settings(mcdb_app)

add_executable(minicachedb
  src/main.cpp
)
target_link_libraries(minicachedb
  PRIVATE mcdb_app mcdb_common mcdb_config
)
mcdb_apply_common_settings(minicachedb)

if (MINICACHEDB_BUILD_TESTS)
  enable_testing()

  add_executable(minicachedb_tests
    tests/config_test.cpp
  )
  target_link_libraries(minicachedb_tests
    PRIVATE mcdb_common mcdb_config
  )
  mcdb_apply_common_settings(minicachedb_tests)

  add_test(NAME minicachedb_tests COMMAND minicachedb_tests)

  if (MINICACHEDB_ENABLE_ASAN)
    set_tests_properties(minicachedb_tests PROPERTIES
      ENVIRONMENT "ASAN_OPTIONS=detect_leaks=0"
    )
  endif()
endif()
