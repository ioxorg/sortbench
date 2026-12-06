cmake_minimum_required(VERSION 3.25)

project(
  sortbench
  VERSION 0.1.0
  DESCRIPTION "Classic sorting algorithms in portable C17"
  LANGUAGES C)

option(SORTBENCH_SANITIZE "Build with AddressSanitizer and UBSan" OFF)
option(SORTBENCH_WERROR "Treat compiler warnings as errors" ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Warnings and sanitizers live on an interface target so every target in the
# project opts in explicitly instead of through global flags.
add_library(sortbench_options INTERFACE)
target_compile_options(
  sortbench_options
  INTERFACE -Wall
            -Wextra
            -Wpedantic
            -Wconversion
            -Wsign-conversion
            -Wshadow
            -Wstrict-prototypes
            -Wmissing-prototypes
            -Wcast-qual
            $<$<BOOL:${SORTBENCH_WERROR}>:-Werror>)
if(SORTBENCH_SANITIZE)
  target_compile_options(sortbench_options INTERFACE -fsanitize=address,undefined
                                                     -fno-omit-frame-pointer -fno-sanitize-recover=all)
  target_link_options(sortbench_options INTERFACE -fsanitize=address,undefined)
endif()

# ---- Library --------------------------------------------------------------
add_library(sortbench src/quadratic.c src/divide.c src/hybrid.c src/distribution.c)
add_library(sortbench::sortbench ALIAS sortbench)
target_include_directories(
  sortbench PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
                   $<INSTALL_INTERFACE:include>)
target_link_libraries(sortbench PRIVATE sortbench_options)
find_library(MATH_LIBRARY m)
if(MATH_LIBRARY)
  target_link_libraries(sortbench PRIVATE ${MATH_LIBRARY})
endif()

# ---- Tests ----------------------------------------------------------------
include(CTest)
if(BUILD_TESTING)
  add_executable(sortbench_tests tests/test_sorts.c)
  target_link_libraries(sortbench_tests PRIVATE sortbench sortbench_options)

  # One CTest entry per algorithm so failures are reported individually.
  foreach(algo IN ITEMS bubble selection insertion shell merge quick heap intro tim counting
                        radix bucket)
    add_test(NAME ${algo} COMMAND sortbench_tests ${algo})
  endforeach()
endif()

# ---- Benchmark ------------------------------------------------------------
add_executable(sortbench_bench bench/bench.c)
target_link_libraries(sortbench_bench PRIVATE sortbench sortbench_options)
