cmake_minimum_required(VERSION 3.22 FATAL_ERROR)

project(cmaked VERSION 0.1.0 LANGUAGES CXX)

option(CMAKED_ENABLE_IPO "Enable interprocedural optimization" ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# System/compiler dependent flags
if(CMAKE_CXX_COMPILER_ID MATCHES Clang)
  if(CMAKE_SYSTEM_NAME MATCHES Linux)
    add_compile_options(-stdlib=libstdc++)
    add_link_options(-stdlib=libstdc++)
  endif()

  add_compile_options(-Wno-gnu-zero-variadic-macro-arguments)
elseif(CMAKE_CXX_COMPILER_ID STREQUAL GNU)
  if(CMAKE_SYSTEM_NAME MATCHES Darwin)
    add_compile_options(-stdlib=libc++)
    add_link_options(-stdlib=libc++)
  endif()
else()
  message(FATAL_ERROR
    "Unsupported compiler '${CMAKE_CXX_COMPILER_ID}' detected! "
    "Please use clang or gcc as a compiler.")
endif()

set(cmaked_is_release "$<OR:$<CONFIG:Release>,$<CONFIG:RelWithDebInfo>>")

if(CMAKED_ENABLE_IPO)
  # Next line is required for absl, etc.
  set(CMAKE_POLICY_DEFAULT_CMP0069 NEW)
  set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELEASE ON)
  set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELWITHDEBINFO ON)

  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU")
    add_link_options("$<${cmaked_is_release}:-flto=auto>")
  endif()
endif()

file(
  DOWNLOAD
  https://github.com/cpm-cmake/CPM.cmake/releases/latest/download/CPM.cmake
  "${CMAKE_CURRENT_BINARY_DIR}/cmake/CPM.cmake"
)
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_BINARY_DIR}/cmake")
include(CPM)
include(CTest)

CPMAddPackage(
  NAME abseil
  URL https://github.com/abseil/abseil-cpp/releases/download/20250814.2/abseil-cpp-20250814.2.tar.gz
  EXCLUDE_FROM_ALL ON
  SYSTEM ON
  OPTIONS
  "BUILD_TESTING OFF"
  "BUILD_SHARED_LIBS OFF"
  "ABSL_ENABLE_INSTALL ON"
  "ABSL_BUILD_TESTING OFF"
  "ABSL_PROPAGATE_CXX_STD ON"
  "ABSL_USE_SYSTEM_INCLUDES ON"
)

CPMAddPackage(
  NAME nlohmann_json
  GITHUB_REPOSITORY nlohmann/json
  VERSION 3.12.0
  EXCLUDE_FROM_ALL ON
  SYSTEM ON
)

if(BUILD_TESTING)
  CPMAddPackage(
    NAME GTest
    GITHUB_REPOSITORY google/googletest
    VERSION 1.17.0
    EXCLUDE_FROM_ALL ON
    SYSTEM ON
    OPTIONS
    "INSTALL_GTEST OFF"
    "gtest_force_shared_crt OFF"
  )
endif()

add_subdirectory(src)

if(BUILD_TESTING)
  add_subdirectory(tests)
endif()
